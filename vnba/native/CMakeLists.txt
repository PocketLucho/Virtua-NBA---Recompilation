# VIRTUA NBA - RECOMP: the project's own program (phase 2). Build from the repository root:
#   cmake -S vnba/native -B build-native -DCMAKE_BUILD_TYPE=Release && cmake --build build-native
cmake_minimum_required(VERSION 3.16)
project(vnba_native CXX C)
set(CMAKE_CXX_STANDARD 17)
set(ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../..)

option(VNBA_BUNDLED_SDL "Link the SDL2 bundled with the sources statically (portable binary)" ON)
if(VNBA_BUNDLED_SDL)
	set(SDL_SHARED OFF CACHE BOOL "" FORCE)
	set(SDL_STATIC ON CACHE BOOL "" FORCE)
	set(SDL_TEST OFF CACHE BOOL "" FORCE)
	add_subdirectory(${ROOT}/core/deps/SDL ${CMAKE_BINARY_DIR}/SDL EXCLUDE_FROM_ALL)
	set(SDL_LIBS SDL2::SDL2main SDL2::SDL2-static)
else()
	find_package(SDL2 REQUIRED)
	set(SDL_LIBS SDL2::SDL2)
endif()

add_executable(VirtuaNBA-Native WIN32 main.cpp vk_present.cpp netplay.cpp updater.cpp ${ROOT}/core/ui/vnba/vnba_menu.cpp)

# The emulated NAOMI (vnba/runtime) linked into the program (phase 2, milestone 6). OFF: loaded at
# run time as a libretro core (vnba_core.so / .dll), as before.
option(VNBA_STATIC_RUNTIME "Link the runtime into the program" ON)
if(VNBA_STATIC_RUNTIME)
	add_subdirectory(${ROOT}/vnba/runtime ${CMAKE_BINARY_DIR}/runtime EXCLUDE_FROM_ALL)
	target_link_libraries(VirtuaNBA-Native PRIVATE vnba_runtime)
	target_compile_definitions(VirtuaNBA-Native PRIVATE VNBA_STATIC_RUNTIME)
	# online play compresses the starting state with the runtime's zlib
	target_include_directories(VirtuaNBA-Native PRIVATE ${ROOT}/core/deps/libchdr/deps/zlib-1.3.1 ${CMAKE_BINARY_DIR}/runtime/zlib)
	target_compile_definitions(VirtuaNBA-Native PRIVATE VNBA_NETPLAY)
endif()
if(WIN32)
	target_link_libraries(VirtuaNBA-Native PRIVATE ws2_32 iphlpapi winhttp)
endif()
target_include_directories(VirtuaNBA-Native PRIVATE ${ROOT}/core ${ROOT}/core/ui/vnba ${ROOT}/core/deps/libretro-common/include ${ROOT}/core/deps/Vulkan-Headers/include)
target_link_libraries(VirtuaNBA-Native PRIVATE ${SDL_LIBS} ${CMAKE_DL_LIBS})
# the release this program belongs to (the GitHub tag, set by the release workflow); empty: a local build
set(VNBA_VERSION "$ENV{VNBA_VERSION}" CACHE STRING "Release tag")
target_compile_definitions(VirtuaNBA-Native PRIVATE VNBA_RELEASE_TAG="${VNBA_VERSION}")
if(WIN32)
	target_sources(VirtuaNBA-Native PRIVATE ${ROOT}/shell/windows/vnba/vnba.rc)
	target_link_options(VirtuaNBA-Native PRIVATE -static)
else()
	target_link_options(VirtuaNBA-Native PRIVATE -static-libstdc++ -static-libgcc)
endif()
