target_sources(${PROJECT_NAME} PRIVATE
        atomiswave.cpp
        atomiswave.h
        awave_regs.h
        awcartridge.cpp
        awcartridge.h
        decrypt.cpp
        decrypt.h
        dinokich.cpp
        dinokich.h
        dinokich_card.cpp
        dinokich_card.h
        gdcartridge.cpp
        gdcartridge.h
        m1cartridge.cpp
        m1cartridge.h
        m4cartridge.cpp
        m4cartridge.h
        midiffb.h
        midiffb.cpp
        multiboard.h
        multiboard.cpp
        naomi_cart.cpp
        naomi_cart.h
        naomi_flashrom.cpp
        naomi_flashrom.h
        naomi_m3comm.cpp
        naomi_m3comm.h
        naomi.h
        naomi_regs.h
        naomi_roms.cpp
        naomi_roms.h
        naomi_roms_input.h
        netdimm.cpp
        netdimm.h
        card_reader.h
        card_reader.cpp
        touchscreen.h
        touchscreen.cpp
        printer.h
        printer.cpp
        systemsp.h
        systemsp.cpp
        hopper.h
        hopper.cpp)

# VIRTUA NBA - RECOMP phase 2, milestone 5: the project's own ROM board / board registers
# (core/vnba/naomi) replace Flycast's naomi.cpp. VNBA_OWN_NAOMI=OFF builds Flycast's for comparison.
option(VNBA_OWN_NAOMI "Use the project's own NAOMI board registers and ROM board" ON)
if(VNBA_OWN_NAOMI)
	target_sources(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../vnba/naomi/vnba_naomi.cpp)
	target_compile_definitions(${PROJECT_NAME} PRIVATE VNBA_OWN_NAOMI)
else()
	target_sources(${PROJECT_NAME} PRIVATE naomi.cpp)
endif()
