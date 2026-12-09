target_sources(${PROJECT_NAME} PRIVATE
        pvr.h
        pvr_mem.h
        pvr_regs.h
        pvr_sb_regs.h
        Renderer_if.h
        spg.h
        ta_const_df.h
        ta_ctx.h
        ta.h
        ta_structs.h)

# VIRTUA NBA - RECOMP phase 2, milestone 6 (video): the project's own PowerVR2 registers, video
# timing, VRAM access and YUV converter, TA input and display list contexts (core/vnba/render).
# NAOMI 1 only: no Elan. VNBA_OWN_VIDEO=OFF builds Flycast's for comparison.
option(VNBA_OWN_VIDEO "Use the project's own PowerVR2 registers, timing, VRAM and TA input" ON)
if(VNBA_OWN_VIDEO)
	target_sources(${PROJECT_NAME} PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/../../vnba/render/vnba_pvr.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/../../vnba/render/vnba_pvr_mem.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/../../vnba/render/vnba_spg.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/../../vnba/render/vnba_ta_fifo.cpp)
else()
	target_sources(${PROJECT_NAME} PRIVATE elan.cpp elan.h elan_struct.h pvr.cpp pvr_mem.cpp
		pvr_regs.cpp pvr_sb_regs.cpp spg.cpp ta.cpp ta_ctx.cpp)
endif()

# With the own video side in the libretro OpenGL build, the project's renderer (vnba_gl.cpp) is
# the only one: its emulator-side interface replaces Flycast's Renderer_if (and the TA parsing
# and helpers only Flycast's renderers used). Other builds keep Flycast's renderers.
if(VNBA_OWN_VIDEO AND LIBRETRO AND USE_OPENGL AND NOT USE_GLES AND NOT USE_GLES2)
	set(VNBA_OWN_RENDERER ON CACHE INTERNAL "")
	target_sources(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../vnba/render/vnba_renderer_if.cpp)
	target_compile_definitions(${PROJECT_NAME} PRIVATE VNBA_OWN_RENDERER)
else()
	set(VNBA_OWN_RENDERER OFF CACHE INTERNAL "")
	target_sources(${PROJECT_NAME} PRIVATE Renderer_if.cpp ta_util.cpp ta_vtx.cpp)
endif()
