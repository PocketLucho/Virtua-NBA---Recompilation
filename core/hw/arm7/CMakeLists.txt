# VIRTUA NBA - RECOMP (phase 2, milestone 4): the sound CPU is the project's own ARM7
# interpreter (core/vnba/sound). VNBA_OWN_SOUND_CPU=OFF builds Flycast's for comparison.
option(VNBA_OWN_SOUND_CPU "Use the project's own ARM7 sound CPU" ON)
target_sources(${PROJECT_NAME} PRIVATE
        arm7.h
        arm_mem.h)	# arm_mem.cpp: with the sound chip (core/hw/aica/CMakeLists.txt)
if(VNBA_OWN_SOUND_CPU)
	target_sources(${PROJECT_NAME} PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/../../vnba/sound/vnba_arm7.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/../../vnba/sound/vnba_arm7_core.h)
else()
	target_sources(${PROJECT_NAME} PRIVATE
		arm7.cpp
		arm7_rec_arm32.cpp
		arm7_rec_arm64.cpp
		arm7_rec_x64.cpp
		arm7_rec.cpp
		arm7_rec.h
		arm-new.h)
endif()
