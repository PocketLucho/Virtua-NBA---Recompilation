target_sources(${PROJECT_NAME} PRIVATE
        maple_cfg.cpp
        maple_cfg.h
        maple_devs.cpp
        maple_devs.h
        maple_helper.cpp
        maple_helper.h
        maple_if.h
        maple_jvs.cpp)

# VIRTUA NBA - RECOMP phase 2, milestone 5: the project's own Maple bus, MIE and JVS board
# (core/vnba/naomi/vnba_maple.cpp) replace Flycast's maple_if.cpp and NAOMI JVS devices.
# VNBA_OWN_MAPLE=OFF builds Flycast's for comparison.
option(VNBA_OWN_MAPLE "Use the project's own Maple bus and JVS I/O" ON)
if(VNBA_OWN_MAPLE)
	target_sources(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../vnba/naomi/vnba_maple.cpp)
	target_compile_definitions(${PROJECT_NAME} PRIVATE VNBA_OWN_MAPLE)
else()
	target_sources(${PROJECT_NAME} PRIVATE maple_if.cpp)
endif()
