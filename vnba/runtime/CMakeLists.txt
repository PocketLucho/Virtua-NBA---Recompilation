# VIRTUA NBA - RECOMP: the project's runtime (phase 2, milestone 6).
#
# A separate build of the emulated NAOMI as a libretro core (vnba_core), listing exactly what it
# is made of: the project's own code (core/vnba) plus the parts of Flycast still used, each with
# the step of the plan that replaces it. Flycast's own build (the top-level CMakeLists.txt) stays
# for the comparisons (all VNBA_OWN_* off) and for the builder program until those steps.
#
#   cmake -S vnba/runtime -B build-runtime -DCMAKE_BUILD_TYPE=Release && cmake --build build-runtime
cmake_minimum_required(VERSION 3.16)
project(vnba_runtime C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
get_filename_component(ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
set(CORE "${ROOT}/core")
set(DEPS "${CORE}/deps")

add_library(vnba_core SHARED)
set_target_properties(vnba_core PROPERTIES PREFIX "" OUTPUT_NAME "vnba_core")

target_sources(vnba_core PRIVATE
	# ---- the project's own code ----
	${CORE}/vnba/front/vnba_libretro.cpp		# entry point, controls, sound, options, paths
	${CORE}/vnba/front/vnba_emulator.cpp		# lifecycle, save states
	${CORE}/vnba/front/vnba_loader.cpp			# ROM sets, BIOS, EEPROM defaults
	${CORE}/vnba/front/vnba_options.cpp			# settings
	${CORE}/vnba/front/vnba_util.cpp			# events, memory regions, clock
	${CORE}/vnba/cpu/vnba_sh4_isa.cpp			# SH-4
	${CORE}/vnba/cpu/vnba_sh4_cpu.cpp
	${CORE}/vnba/cpu/vnba_sh4_mmr.cpp
	${CORE}/vnba/cpu/vnba_sh4_sched.cpp
	${CORE}/vnba/cpu/vnba_mem.cpp
	${CORE}/vnba/cpu/vnba_mmu.cpp
	${CORE}/vnba/cpu/vnba_sh4_rom.cpp
	${CORE}/vnba/cpu/vnba_block.cpp
	${CORE}/vnba/board/vnba_bus.cpp				# NAOMI board
	${CORE}/vnba/board/vnba_dmac.cpp
	${CORE}/vnba/board/vnba_holly.cpp
	${CORE}/vnba/board/vnba_intc.cpp
	${CORE}/vnba/board/vnba_nvmem.cpp
	${CORE}/vnba/board/vnba_tmu.cpp
	${CORE}/vnba/naomi/vnba_naomi.cpp
	${CORE}/vnba/naomi/vnba_maple.cpp
	${CORE}/vnba/sound/vnba_aica.cpp			# sound
	${CORE}/vnba/sound/vnba_aica_channels.cpp
	${CORE}/vnba/sound/vnba_aica_dsp.cpp
	${CORE}/vnba/sound/vnba_aica_if.cpp
	${CORE}/vnba/sound/vnba_aica_survey.cpp
	${CORE}/vnba/sound/vnba_arm7.cpp
	${CORE}/vnba/render/vnba_pvr.cpp			# video
	${CORE}/vnba/render/vnba_pvr_mem.cpp
	${CORE}/vnba/render/vnba_spg.cpp
	${CORE}/vnba/render/vnba_ta_fifo.cpp
	${CORE}/vnba/render/vnba_renderer_if.cpp
	${CORE}/vnba/render/vnba_gl.cpp
	${CORE}/vnba/render/vnba_ta.cpp
	${CORE}/vnba/render/vnba_tex.cpp
	${CORE}/vnba/render/vnba_view.cpp
	${CORE}/vnba/render/vnba_pvr_survey.cpp
	${CORE}/hw/sh4/aot/aot_boot.cpp				# recompiled game module: loading, running
	${CORE}/hw/sh4/aot/aot_executor.cpp
	${CORE}/hw/sh4/aot/aot_module.cpp
	${CORE}/hw/sh4/aot/aot_static.cpp
	${CORE}/hw/sh4/aot/aot_table_stub.cpp

	# ---- Flycast, until the step that replaces it ----
	# step 5 (own block generator): decoder, SHIL, SSA, C++ emitter, block manager (also the
	# page write protection of the AOT executor, until the platform step), JIT
	${CORE}/hw/sh4/dyna/aot_emit.cpp
	${CORE}/hw/sh4/dyna/blockmanager.cpp
	${CORE}/hw/sh4/dyna/decoder.cpp
	${CORE}/hw/sh4/dyna/driver.cpp
	${CORE}/hw/sh4/dyna/shil.cpp
	${CORE}/hw/sh4/dyna/ssa.cpp
	${CORE}/hw/sh4/sh4_opcode_list.cpp
	# platform step: RAM write watch for network rollback, used by the fault handlers
	${CORE}/hw/mem/mem_watch.cpp
	# libretro's OpenGL loader
	${DEPS}/libretro-common/glsm/glsm.c
	${DEPS}/libretro-common/glsym/glsym_gl.c
	${DEPS}/libretro-common/glsym/rglgen.c
	${DEPS}/libretro-common/compat/compat_strl.c
	${DEPS}/xxHash/xxhash.c
)

# platform layer (page protection, fault handler): the next step replaces it
if(WIN32)
	target_sources(vnba_core PRIVATE ${CORE}/windows/fault_handler.cpp ${CORE}/windows/unwind_info.cpp
		${CORE}/windows/win_vmem.cpp)
else()
	target_sources(vnba_core PRIVATE ${CORE}/linux/common.cpp ${CORE}/linux/context.cpp
		${CORE}/linux/posix_vmem.cpp ${CORE}/linux/unwind_info.cpp)
endif()
if(CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64|amd64")
	target_sources(vnba_core PRIVATE ${CORE}/rec-x64/rec_x64.cpp)
endif()

target_include_directories(vnba_core PRIVATE
	${CORE} ${DEPS} ${ROOT}/shell/libretro
	${DEPS}/libretro-common/include
	${DEPS}/xxHash
	${DEPS}/nowide/include
	${DEPS}/xbyak
	${DEPS}/glm
	${DEPS}/stb)
target_compile_definitions(vnba_core PRIVATE
	LIBRETRO HAVE_OPENGL HAVE_OIT USE_OPENGL NDEBUG
	VNBA_OWN_BOARD VNBA_OWN_MAPLE VNBA_OWN_NAOMI VNBA_OWN_RENDERER VNBA_OWN_FRONT
	XXH_INLINE_ALL)
if(MSVC)
	target_compile_options(vnba_core PRIVATE /O2)
else()
	target_compile_options(vnba_core PRIVATE -fno-strict-aliasing $<$<CONFIG:Release>:-O3>)
endif()

# zlib (zip archives) and nowide (UTF-8 file names on Windows)
set(ZLIB_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
add_subdirectory(${DEPS}/libchdr/deps/zlib-1.3.1 zlib EXCLUDE_FROM_ALL)
set_target_properties(zlibstatic PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(vnba_core PRIVATE ${DEPS}/libchdr/deps/zlib-1.3.1 ${CMAKE_CURRENT_BINARY_DIR}/zlib)
add_subdirectory(${DEPS}/nowide nowide EXCLUDE_FROM_ALL)
target_link_libraries(vnba_core PRIVATE zlibstatic nowide::nowide)

if(WIN32)
	target_link_libraries(vnba_core PRIVATE winmm ws2_32)
	target_link_options(vnba_core PRIVATE -static)
else()
	find_package(Threads REQUIRED)
	target_link_libraries(vnba_core PRIVATE Threads::Threads ${CMAKE_DL_LIBS})
	if(NOT APPLE)
		target_link_options(vnba_core PRIVATE -Wl,--no-undefined
			"-Wl,--version-script,${ROOT}/shell/libretro/link.T")
	endif()
endif()
