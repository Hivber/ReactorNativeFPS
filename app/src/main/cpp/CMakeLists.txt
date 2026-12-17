cmake_minimum_required(VERSION 3.22.1)
project(reactor_native LANGUAGES C CXX)

include(FetchContent)
set(INTERPROCEDURAL_OPTIMIZATION OFF CACHE BOOL "" FORCE)
set(ENABLE_ALL_WARNINGS OFF CACHE BOOL "" FORCE)
set(DEBUG_RENDERER_IN_DEBUG_AND_RELEASE OFF CACHE BOOL "" FORCE)
set(PROFILER_IN_DEBUG_AND_RELEASE OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    JoltPhysics
    GIT_REPOSITORY https://github.com/jrouwe/JoltPhysics.git
    GIT_TAG v5.7.0
    GIT_SHALLOW TRUE
)
FetchContent_GetProperties(JoltPhysics)
if(NOT joltphysics_POPULATED)
    FetchContent_Populate(JoltPhysics)
endif()
add_subdirectory(${joltphysics_SOURCE_DIR}/Build ${joltphysics_BINARY_DIR})
add_library(ccd STATIC
    third_party/libccd/ccd.c
    third_party/libccd/mpr.c
    third_party/libccd/polytope.c
    third_party/libccd/support.c
    third_party/libccd/vec3.c)
target_include_directories(ccd PUBLIC third_party/libccd)
target_compile_definitions(ccd PUBLIC CCD_SINGLE CCD_STATIC_DEFINE)
set_target_properties(ccd PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED YES)

add_library(reactor_native SHARED reactor_native.cpp glb_models.cpp landscape.cpp vrm_loader.cpp physics_world.cpp)
target_include_directories(reactor_native PRIVATE third_party/vrm)
target_compile_features(reactor_native PRIVATE cxx_std_17)
target_compile_options(reactor_native PRIVATE -Wall -Wextra -Wno-unused-parameter)
find_library(log-lib log)
find_library(gles-lib GLESv3)
target_link_libraries(reactor_native PRIVATE ${log-lib} ${gles-lib} ccd Jolt)
