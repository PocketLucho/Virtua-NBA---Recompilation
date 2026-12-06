target_sources(${PROJECT_NAME} PRIVATE
        at93cxx.cpp
        at93cxx.h
        flashrom.cpp
        flashrom.h
        nvmem.h
        x76f100.cpp
        x76f100.h)

# VIRTUA NBA - RECOMP phase 2, milestone 5: own BIOS ROM / backup RAM (core/vnba/board/vnba_nvmem.cpp)
option(VNBA_OWN_BOARD "Use the project's own SH-4 INTC/TMU/DMAC and NAOMI bus" ON)
if(VNBA_OWN_BOARD)
	target_sources(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../vnba/board/vnba_nvmem.cpp)
else()
	target_sources(${PROJECT_NAME} PRIVATE nvmem.cpp)
endif()
