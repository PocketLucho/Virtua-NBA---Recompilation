target_sources(${PROJECT_NAME} PRIVATE
        aica.h
        aica_if.cpp
        aica_if.h
        aica_mem.h
        dsp.h
        sgc_if.h
        ../../vnba/sound/vnba_aica_survey.cpp)

# VIRTUA NBA - RECOMP (phase 2, milestone 4): the project's own sound chip (core/vnba/sound).
# VNBA_OWN_SOUND_CHIP=OFF builds Flycast's for comparison.
option(VNBA_OWN_SOUND_CHIP "Use the project's own AICA" ON)
if(VNBA_OWN_SOUND_CHIP)
	target_sources(${PROJECT_NAME} PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/../../vnba/sound/vnba_aica.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/../../vnba/sound/vnba_aica_channels.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/../../vnba/sound/vnba_aica_dsp.cpp)
else()
	target_sources(${PROJECT_NAME} PRIVATE aica.cpp aica_mem.cpp sgc_if.cpp ../arm7/arm_mem.cpp
		dsp.cpp dsp_arm32.cpp dsp_arm64.cpp dsp_interp.cpp dsp_x64.cpp dsp_x86.cpp)
endif()
