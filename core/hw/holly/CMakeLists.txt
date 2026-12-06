target_sources(${PROJECT_NAME} PRIVATE
        holly_intc.h
        sb.h
        sb_mem.cpp
        sb_mem.h)

# VIRTUA NBA - RECOMP phase 2, milestone 5: own system bus registers and Holly interrupt
# controller (core/vnba/board/vnba_holly.cpp), part of the own board (same option as hw/sh4).
option(VNBA_OWN_BOARD "Use the project's own SH-4 INTC/TMU/DMAC and NAOMI bus" ON)
if(VNBA_OWN_BOARD)
	target_sources(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../vnba/board/vnba_holly.cpp)
else()
	target_sources(${PROJECT_NAME} PRIVATE holly_intc.cpp sb.cpp)
endif()
