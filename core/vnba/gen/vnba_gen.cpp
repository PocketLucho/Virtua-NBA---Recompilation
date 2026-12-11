// VIRTUA NBA - RECOMP: the builder's code generator (phase 2, milestone 6, last step). Replaces
// Flycast's decoder + SHIL + SSA + C++ emitter (hw/sh4/dyna, aot_static.cpp) for making the game
// module from the user's ROM.
//
// When the game reaches its entry point (the program is in RAM), the builder:
//  1. finds the code: the entry points listed in vnba_seeds.txt, every 32-bit word of the program
//     that points into it and looks like code (no undefined instruction in what it reaches), and
//     the successors of each block (branch target, fall-through, return address after a call).
//     Code outside the program image (copied to low RAM by the game) only at listed entries.
//  2. cuts it into blocks with the same rules as before (vnba_block.cpp: the recompiler's limits,
//     cycle counts and successors), each block for the FPU modes it may run in (SZ = 0, and SZ = 1
//     when it has FPU instructions);
//  3. writes each block as a C++ function that does what the interpreter would do for it: charge
//     the block's cycles up front, run each instruction through the interpreter's own function for it
//     (OpPtr, passed by the program to the module), and handle the branch at the end (the delay
//     slot inside the block, as the recompiled code always did);
//  4. splits them into 32 files plus the table the program looks blocks up in.
// The executor checks each block against the RAM (hash of its code) before running it, so a
// block is only ever used for the code it was made from.
#include "types.h"
#include "vnba/cpu/vnba_block.h"
#include "hw/sh4/sh4_if.h"
#include "hw/sh4/sh4_mem.h"
#include "hw/sh4/sh4_opcode_list.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <vector>

namespace vnba::gen {
namespace {

using vnba::sh4::BlockEnd;
using vnba::sh4::BlockInfo;

constexpr u32 kProgStart = 0x0C020000;	// the program image, loaded verbatim from the ROM
constexpr u32 kProgEnd = 0x0C220000;
constexpr u32 kFpuMask = 0x00180003;	// PR, SZ, RM: what the code of a block depends on

bool inProgram(u32 a)
{
	const u32 p = a & 0x1FFFFFFF;
	return p >= kProgStart && p < kProgEnd && (a & 1) == 0;
}

u32 codeHash(u32 addr, u32 size)
{
	u32 h = 2166136261u;
	for (u32 i = 0; i < size; i += 2) {
		const u16 op = IReadMem16(addr + i);
		h = (h ^ (op & 0xff)) * 16777619u;
		h = (h ^ (op >> 8)) * 16777619u;
	}
	return h;
}

bool analyze(u32 pc, u32 fpscr, BlockInfo& out)
{
	fpscr_t f;
	f.full = fpscr;
	try {
		return vnba::sh4::analyzeBlock(pc, f, out) && out.size != 0;
	} catch (...) {
		return false;
	}
}

std::string hex(u32 v)
{
	char b[16];
	snprintf(b, sizeof(b), "0x%08Xu", v);
	return b;
}

std::string hex4(u32 v)
{
	char b[16];
	snprintf(b, sizeof(b), "0x%04X", v);
	return b;
}

// one instruction through the interpreter's function for it (PC as the interpreter has it:
// the next instruction)
std::string interp(u32 addr, u16 op)
{
	return "\tctx->pc = " + hex(addr + 2) + "; OpPtr[" + hex4(op) + "](ctx, " + hex4(op) + ");\n";
}

// the 32 x (ROTCL r1 ; DIV1 r2,r3) sequence after a DIV0 (same rules as vnba_block.cpp)
bool divisionSequence(u32 at, int& r1, int& r2, int& r3)
{
	u32 match = 1;
	for (int i = 0; i < 32; i++)
	{
		u16 o = IReadMem16(at);
		at += 2;
		if ((o & 0xF0FF) != 0x4024)
			break;
		const int n = (o >> 8) & 0xf;
		if (r1 == -1) r1 = n;
		else if (r1 != n) break;
		match++;
		o = IReadMem16(at);
		at += 2;
		if ((o & 0xF00F) != 0x3004)
			break;
		const int dm = (o >> 4) & 0xf, dn = (o >> 8) & 0xf;
		if (r2 == -1) r2 = dm;
		else if (r2 != dm) break;
		if (r2 == r1) break;
		if (r3 == -1) r3 = dn;
		else if (r3 != dn) break;
		if (r3 == r1) break;
		match++;
	}
	return match == 65;
}

struct Block
{
	u32 vaddr, fpu, hash, size;
	std::string name;
	std::string code;
};

// C++ for a block: what the interpreter does, with the delay slot of a branch inside the block
std::string emitBlock(const BlockInfo& info, const std::string& name)
{
	std::string s = "void " + name + "(Sh4Context *ctx)\n{\n";
	s += "\tctx->cycle_counter -= " + std::to_string(info.cycles) + ";\n";
	const u32 end = info.pc + info.size;
	for (u32 a = info.pc; a < end; a += 2)
	{
		const u16 op = IReadMem16(a);
		auto is = [op](u32 mask, u32 key) { return (op & mask) == key; };
		const bool delayed = a + 4 == end && (is(0xFF00, 0x8D00) || is(0xFF00, 0x8F00) || is(0xF000, 0xA000)
				|| is(0xF000, 0xB000) || is(0xF0FF, 0x0023) || is(0xF0FF, 0x0003) || is(0xF0FF, 0x402B)
				|| is(0xF0FF, 0x400B) || op == 0x000B);
		if (op == 0x0019 || is(0xF00F, 0x2007)) {	// div0u, div0s: a whole division?
			int r1 = -1, r2 = -1, r3 = -1;
			if (op != 0x0019) {
				r2 = (op >> 4) & 0xf;
				r3 = (op >> 8) & 0xf;
			}
			if (a + 130 <= end && divisionSequence(a + 2, r1, r2, r3)) {
				s += std::string(op == 0x0019 ? "\tvnba_div32u(ctx, " : "\tvnba_div32s(ctx, ")
						+ std::to_string(r1) + ", " + std::to_string(r2) + ", " + std::to_string(r3) + ");\n";
				a += 128;
				continue;
			}
		}
		if (!delayed) {
			if (op == 0x002B) {
				// rte: the interpreter runs the slot itself (with SR restored), counting its cycles
				// as it does for any instruction: the block's charge stands
				s += "\t{\n\tconst int cc = ctx->cycle_counter;\n" + interp(a, op) + "\tctx->cycle_counter = cc;\n\t}\n";
				break;
			}
			s += interp(a, op);		// includes bt / bf (no delay slot)
			continue;
		}
		// a delayed branch: target and return address as the interpreter computes them before
		// the slot, the slot, then the jump
		const u16 slot = IReadMem16(a + 2);
		const s32 d8 = (s8)(op & 0xff) * 2, d12 = (((s32)op << 20) >> 20) * 2;
		const std::string rn = "ctx->r[" + std::to_string((op >> 8) & 0xf) + "]";
		std::string target;
		bool call = false;
		std::string pre;
		if (is(0xFF00, 0x8D00) || is(0xFF00, 0x8F00)) {		// bt/s, bf/s: the slot runs either way
			pre = std::string("\tconst bool taken = ") + (is(0xFF00, 0x8D00) ? "ctx->sr.T != 0" : "ctx->sr.T == 0") + ";\n";
			target = "taken ? " + hex(a + 4 + d8) + " : " + hex(a + 4);
		}
		else if (is(0xF000, 0xA000)) target = hex(a + 4 + d12);			// bra
		else if (is(0xF000, 0xB000)) { target = hex(a + 4 + d12); call = true; }	// bsr
		else if (is(0xF0FF, 0x0023)) pre = "\tconst u32 target = " + hex(a + 4) + " + " + rn + ";\n";	// braf
		else if (is(0xF0FF, 0x0003)) { pre = "\tconst u32 target = " + hex(a + 4) + " + " + rn + ";\n"; call = true; }	// bsrf
		else if (is(0xF0FF, 0x402B)) pre = "\tconst u32 target = " + rn + ";\n";	// jmp
		else if (is(0xF0FF, 0x400B)) { pre = "\tconst u32 target = " + rn + ";\n"; call = true; }	// jsr
		else pre = "\tconst u32 target = ctx->pr;\n";					// rts
		if (target.empty())
			target = "target";
		s += pre;
		s += interp(a + 2, slot);
		if (call)
			s += "\tctx->pr = " + hex(a + 4) + ";\n";
		s += "\tctx->pc = " + target + ";\n";
		break;
	}
	if (info.checksInterrupts())
		s += "\taot_update_intc();\n";
	s += "}\n\n";
	return s;
}

// trial analysis of what a pointer target reaches: data taken for code almost always contains
// an undefined instruction
bool plausibleCode(u32 start, const std::set<u32>& known)
{
	std::deque<u32> work{ start };
	std::set<u32> local{ start };
	int budget = 400;
	while (!work.empty())
	{
		const u32 pc = work.front();
		work.pop_front();
		if (known.count(pc) != 0)
			continue;
		if (--budget < 0)
			return true;
		BlockInfo b;
		if (!analyze(pc, 0x00040001, b))
			return false;
		for (u32 a = pc; a < pc + b.size; a += 2)
			if (strcmp(OpDesc[IReadMem16(a)]->diss, "missing") == 0)
				return false;
		const u32 ret = b.end == BlockEnd::StaticCall || b.end == BlockEnd::DynamicCall ? b.pc + b.size : 0xFFFFFFFFu;
		for (u32 n : { b.jump, b.next, ret })
			if (inProgram(n) && local.insert(n & 0x1FFFFFFF).second)
				work.push_back(n & 0x1FFFFFFF);
	}
	return true;
}

class Generator
{
public:
	void run(const char *seedFile)
	{
		size_t fileSeeds = 0;
		std::vector<u32> rawSeeds;	// code outside the program image: listed entries only
		if (FILE *f = fopen(seedFile, "r"))
		{
			unsigned a;
			while (fscanf(f, "%x%*[^\n]", &a) == 1)
			{
				if (inProgram(a))
					push(a);
				else if (((a >> 26) & 7) == 3 && (a >> 29) != 7 && (a & 0x01FFFFFF) < (kProgStart & 0x01FFFFFF))
					rawSeeds.push_back(a);
				fileSeeds++;
			}
			fclose(f);
		}
		drain();
		size_t ptrSeeds = 0;
		for (u32 a = kProgStart; a < kProgEnd; a += 4)
		{
			const u32 v = ReadMem32_nommu(a);
			if (inProgram(v) && seen.count(v & 0x1FFFFFFF) == 0 && plausibleCode(v & 0x1FFFFFFF, seen)) {
				const size_t before = seen.size();
				push(v);
				ptrSeeds += seen.size() - before;
			}
		}
		drain();
		for (u32 pc : rawSeeds)
			for (u32 cfg : kFpuConfigs)
			{
				BlockInfo b;
				if (!analyze(pc, cfg, b)) {
					failed++;
					break;
				}
				add(b, cfg);
				if (!b.hasFpu)
					break;
			}
		fprintf(stderr, "VNBA generator: %zu seeds from file, %zu code pointers, %zu addresses, %zu blocks, %zu undecodable\n",
				fileSeeds, ptrSeeds, seen.size(), blocks.size(), failed);
	}

	bool write(const char *outDir, int units)
	{
		std::vector<const Block *> items;
		for (auto& kv : blocks)
			items.push_back(&kv.second);	// sorted by (vaddr, fpu, hash)
		const size_t per = (items.size() + units - 1) / units;
		for (int u = 0; u < units; u++)
		{
			char path[1024];
			snprintf(path, sizeof(path), "%s/aot_gen_%02d.cpp", outDir, u);
			FILE *f = fopen(path, "w");
			if (f == nullptr)
				return false;
			fputs("// Generated from your ROM by the VIRTUA NBA - RECOMP builder -- do not distribute\n"
					"#include \"vnba/gen/vnba_gen_prelude.h\"\n\n", f);
			for (size_t i = u * per; i < std::min(items.size(), (u + 1) * per); i++)
				fputs(items[i]->code.c_str(), f);
			fclose(f);
		}
		char path[1024];
		snprintf(path, sizeof(path), "%s/aot_gen_table.cpp", outDir);
		FILE *f = fopen(path, "w");
		if (f == nullptr)
			return false;
		fputs("// Generated from your ROM by the VIRTUA NBA - RECOMP builder -- do not distribute\n"
				"#include \"hw/sh4/aot/aot_runtime.h\"\n\n", f);
		for (const Block *b : items)
			fprintf(f, "void %s(Sh4Context *);\n", b->name.c_str());
		fputs("\nconst AotBlockEntry aot_blocks[] = {\n", f);
		for (const Block *b : items)
			fprintf(f, "\t{ 0x%08Xu, 0x%06Xu, 0x%08Xu, %uu, %s },\n", b->vaddr, b->fpu, b->hash, b->size, b->name.c_str());
		fputs("};\nconst size_t aot_block_count = sizeof(aot_blocks) / sizeof(aot_blocks[0]);\n", f);
		fclose(f);
		fprintf(stderr, "VNBA generator: %zu blocks in %d files -> %s\n", items.size(), units, outDir);
		return true;
	}

private:
	// PR=0 SZ=0 RM=1 (the game's default), and SZ=1 (64-bit fmov), also used by the game
	static constexpr u32 kFpuConfigs[2] = { 0x00040001, 0x00140001 };

	void push(u32 a)
	{
		if (a == 0xFFFFFFFF || !inProgram(a))
			return;
		a &= 0x1FFFFFFF;	// the game runs from the P0 addresses
		if (seen.insert(a).second)
			work.push_back(a);
	}

	void add(const BlockInfo& b, u32 cfg)
	{
		if ((b.pc & 0x1FFFFFFF) < 0x00200000)
			return;		// BIOS: never generated
		const u32 fpu = cfg & kFpuMask;
		const u32 hash = codeHash(b.pc, b.size);
		const auto key = std::make_tuple(b.pc, fpu, hash);
		if (blocks.count(key) != 0)
			return;
		char name[64];
		snprintf(name, sizeof(name), "b_%08X_%06X_%08X", b.pc, fpu, hash);
		blocks[key] = Block{ b.pc, fpu, hash, b.size, name, emitBlock(b, name) };
	}

	void drain()
	{
		while (!work.empty())
		{
			const u32 pc = work.front();
			work.pop_front();
			for (int c = 0; c < 2; c++)
			{
				BlockInfo b;
				if (!analyze(pc, kFpuConfigs[c], b)) {
					failed++;
					break;
				}
				if (c == 1 && !b.hasFpu)
					break;
				add(b, kFpuConfigs[c]);
				if (c == 0) {
					push(b.jump);
					push(b.next);
					if (b.end == BlockEnd::StaticCall || b.end == BlockEnd::DynamicCall)
						push(b.pc + b.size);	// return address
				}
				if (!b.hasFpu)
					break;
			}
		}
	}

	std::deque<u32> work;
	std::set<u32> seen;
	std::map<std::tuple<u32, u32, u32>, Block> blocks;
	size_t failed = 0;
};

} // namespace

// Builder: the program is in RAM (game entry point reached). VNBA_AOT_STATIC: the seed list,
// VNBA_GENERATE: the output folder. Exits the program.
[[noreturn]] void generate()
{
	const char *seeds = getenv("VNBA_AOT_STATIC");
	const char *outDir = getenv("VNBA_GENERATE");
	Generator g;
	g.run(seeds != nullptr ? seeds : "");
	const bool ok = outDir != nullptr && g.write(outDir, 32);
	fflush(stderr);
	std::_Exit(ok ? 0 : 2);
}

} // namespace vnba::gen
