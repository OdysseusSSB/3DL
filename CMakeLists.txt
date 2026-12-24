cmake_minimum_required(VERSION 3.24)
project(bgfx_c_starter LANGUAGES C CXX)   # CXX is needed to build bgfx itself

set(CMAKE_C_STANDARD 11)
include(FetchContent)

# Pinned versions, so every developer builds the same code
set(BGFX_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BGFX_INSTALL        OFF CACHE BOOL "" FORCE)
FetchContent_Declare(bgfx.cmake
    GIT_REPOSITORY https://github.com/bkaradzic/bgfx.cmake.git
    GIT_TAG        v1.178.9699-627)

set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON  CACHE BOOL "" FORCE)
FetchContent_Declare(SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG        release-3.4.22
    GIT_SHALLOW    TRUE)

FetchContent_MakeAvailable(bgfx.cmake SDL3)

add_executable(app src/main.c)
target_link_libraries(app PRIVATE bgfx bx SDL3::SDL3-static)
# Same output folder for every generator (no Debug/Release subfolders)
set_target_properties(app PROPERTIES
    LINKER_LANGUAGE CXX
    RUNTIME_OUTPUT_DIRECTORY "$<1:${CMAKE_BINARY_DIR}/bin>")

if(WIN32)
    set(PROFILES s_5_0 spirv)
elseif(APPLE)
    set(PROFILES metal)
else()
    set(PROFILES 430 spirv)
endif()

# Where bgfx_shader.sh lives
FetchContent_GetProperties(bgfx SOURCE_DIR BGFX_SOURCE)

foreach(type VERTEX FRAGMENT)
    string(SUBSTRING ${type} 0 1 initial)
    string(TOLOWER ${initial} initial)
    bgfx_compile_shaders(
        TYPE ${type}
        SHADERS ${CMAKE_SOURCE_DIR}/shaders/${initial}s_triangle.sc
        VARYING_DEF ${CMAKE_SOURCE_DIR}/shaders/varying.def.sc
        INCLUDE_DIRS ${BGFX_SOURCE}/src
        PROFILES ${PROFILES}
        OUTPUT_DIR ${CMAKE_BINARY_DIR}/bin/shaders
        OUT_FILES_VAR ${type}_BINS)
endforeach()

add_custom_target(shaders DEPENDS ${VERTEX_BINS} ${FRAGMENT_BINS})
add_dependencies(app shaders)
