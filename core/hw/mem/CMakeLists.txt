target_sources(${PROJECT_NAME} PRIVATE
        addrspace.h
        mem_watch.cpp
        mem_watch.h)

# VIRTUA NBA - RECOMP: own address space (core/vnba/cpu/vnba_mem.cpp) with VNBA_OWN_SH4
option(VNBA_OWN_SH4 "Use the project's own SH-4 CPU" ON)
if(NOT VNBA_OWN_SH4)
	target_sources(${PROJECT_NAME} PRIVATE addrspace.cpp)
endif()
