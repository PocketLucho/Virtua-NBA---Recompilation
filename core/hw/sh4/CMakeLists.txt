target_sources(${PROJECT_NAME} PRIVATE
        dyna/aot_emit.cpp
        aot/aot_executor.cpp
        aot/aot_boot.cpp
        aot/aot_static.cpp
        dyna/blockmanager.cpp
        dyna/blockmanager.h
        dyna/decoder.cpp
        dyna/decoder.h
        dyna/decoder_opcodes.h
        dyna/driver.cpp
        dyna/ngen.h
        dyna/shil_canonical.h
        dyna/shil.cpp
        dyna/shil.h
        dyna/ssa.cpp
        dyna/ssa.h
        dyna/ssa_regalloc.h
        fsca-table.h
        interpr/sh4_opcodes.h
        modules/ccn.h
        modules/dmac.h
        modules/mmu.h
        modules/modules.h
        modules/wince.h
        sh4_cache.h
        sh4_cycles.h
        sh4_core.h
        sh4_if.h
        sh4_interpreter.h
        sh4_interrupts.h
        sh4_mem.h
        sh4_mmr.h
        sh4_opcode_list.cpp
        sh4_opcode_list.h
        sh4_rom.h
        sh4_sched.h
        )

set(VNBA_AOT_DIR "" CACHE PATH "Directory with generated AOT translation units")
if(VNBA_AOT_DIR)
	file(GLOB VNBA_AOT_SOURCES "${VNBA_AOT_DIR}/aot_gen_*.cpp")
	if(MSVC)
		set_source_files_properties(${VNBA_AOT_SOURCES} PROPERTIES COMPILE_OPTIONS "/O2;/w;/bigobj")
	else()
		set_source_files_properties(${VNBA_AOT_SOURCES} PROPERTIES COMPILE_OPTIONS "-fno-strict-aliasing;-O2;-w")
	endif()
	target_sources(${PROJECT_NAME} PRIVATE ${VNBA_AOT_SOURCES})
else()
	target_sources(${PROJECT_NAME} PRIVATE aot/aot_table_stub.cpp)
endif()
target_sources(${PROJECT_NAME} PRIVATE aot/aot_module.cpp aot/aot_dll_api.h)

# VIRTUA NBA - RECOMP phase 2: the project's own interrupt controller, timers and DMA controller
# (core/vnba/board) replace Flycast's. VNBA_OWN_BOARD=OFF builds Flycast's for comparison.
option(VNBA_OWN_BOARD "Use the project's own SH-4 INTC/TMU/DMAC and NAOMI bus" ON)
if(VNBA_OWN_BOARD)
	target_sources(${PROJECT_NAME} PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/../../vnba/board/vnba_intc.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/../../vnba/board/vnba_tmu.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/../../vnba/board/vnba_dmac.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/../../vnba/board/vnba_bus.cpp)
	target_compile_definitions(${PROJECT_NAME} PRIVATE VNBA_OWN_BOARD)
else()
	target_sources(${PROJECT_NAME} PRIVATE modules/dmac.cpp modules/intc.cpp modules/tmu.cpp sh4_interrupts.cpp)
endif()

# graphics feature survey (milestone 3), always built, off unless VNBA_PVR_SURVEY is set
target_sources(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../vnba/render/vnba_pvr_survey.cpp)
if(LIBRETRO AND USE_OPENGL)
	# the project's own renderer (milestone 3), for the libretro build used by the own program
	target_sources(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../vnba/render/vnba_gl.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/../../vnba/render/vnba_ta.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/../../vnba/render/vnba_tex.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/../../vnba/render/vnba_view.cpp)
endif()

# VIRTUA NBA - RECOMP phase 2, milestone 6: the project's own SH-4 CPU (core/vnba/cpu).
# Step 1: instruction semantics (vnba_sh4_isa.cpp, checked with vnba/tools/sh4_fuzz).
# Step 2: interpreter, register banks, FPU mode, timeslice update (vnba_sh4_cpu.cpp).
# Step 3: on-chip registers and peripherals, store queues (vnba_sh4_mmr.cpp).
# Step 4: event scheduler (vnba_sh4_sched.cpp).
# Step 5: address space and memory map (vnba_mem.cpp, plus hw/mem/CMakeLists.txt), MMU
# (vnba_mmu.cpp), FSCA table (vnba_sh4_rom.cpp).
# VNBA_OWN_SH4=OFF builds Flycast's for comparison.
option(VNBA_OWN_SH4 "Use the project's own SH-4 CPU" ON)
if(VNBA_OWN_SH4)
	target_sources(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../vnba/cpu/vnba_sh4_isa.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/../../vnba/cpu/vnba_sh4_cpu.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/../../vnba/cpu/vnba_sh4_mmr.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/../../vnba/cpu/vnba_sh4_sched.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/../../vnba/cpu/vnba_mem.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/../../vnba/cpu/vnba_mmu.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/../../vnba/cpu/vnba_sh4_rom.cpp)
else()
	target_sources(${PROJECT_NAME} PRIVATE interpr/sh4_fpu.cpp interpr/sh4_opcodes.cpp
		interpr/sh4_interpreter.cpp sh4_cycles.cpp sh4_core_regs.cpp
		sh4_mmr.cpp storeq.cpp modules/bsc.cpp modules/ccn.cpp modules/cpg.cpp modules/rtc.cpp
		modules/serial.cpp modules/ubc.cpp sh4_sched.cpp sh4_mem.cpp
		modules/mmu.cpp modules/fastmmu.cpp sh4_rom.cpp)
endif()
# Step 6: block analysis for the AOT executor's interpreter fallback (vnba_block.cpp; always
# built, the executor calls it).
target_sources(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../vnba/cpu/vnba_block.cpp)
