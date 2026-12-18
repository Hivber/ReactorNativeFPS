cmake_minimum_required(VERSION 3.22.1)
project(reactor_native LANGUAGES C CXX)
add_library(ccd STATIC
    third_party/libccd/ccd.c
    third_party/libccd/mpr.c
    third_party/libccd/polytope.c
    third_party/libccd/support.c
    third_party/libccd/vec3.c)
target_include_directories(ccd PUBLIC third_party/libccd)
target_compile_definitions(ccd PUBLIC CCD_SINGLE CCD_STATIC_DEFINE)
set_target_properties(ccd PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED YES)

add_library(reactor_native SHARED reactor_native.cpp glb_models.cpp landscape.cpp vrm_loader.cpp)
target_include_directories(reactor_native PRIVATE third_party/vrm)
target_compile_features(reactor_native PRIVATE cxx_std_17)
target_compile_options(reactor_native PRIVATE -Wall -Wextra -Wno-unused-parameter)
find_library(log-lib log)
find_library(gles-lib GLESv3)
target_link_libraries(reactor_native PRIVATE ${log-lib} ${gles-lib} ccd)
