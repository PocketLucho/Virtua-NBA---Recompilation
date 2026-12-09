// VIRTUA NBA - RECOMP: block analysis for the interpreter fallback (see vnba_block.cpp).
#pragma once
#include "types.h"
#include "hw/sh4/sh4_if.h"

namespace vnba::sh4 {

enum class BlockEnd { Interrupt, StaticJump, StaticCall, DynamicJump, DynamicCall, DynamicReturn,
	DynamicInterrupt, StaticInterrupt, CondFalse, CondTrue };

struct BlockInfo
{
	u32 pc = 0;
	u32 size = 0;		// bytes
	u32 cycles = 0;		// SH-4 cycles charged for the whole block
	BlockEnd end = BlockEnd::Interrupt;

	bool checksInterrupts() const {
		return end == BlockEnd::StaticInterrupt || end == BlockEnd::DynamicInterrupt;
	}
};

// false: an exception was raised instead (already delivered to the CPU)
bool analyzeBlock(u32 pc, const fpscr_t& fpu, BlockInfo& out);

} // namespace vnba::sh4
