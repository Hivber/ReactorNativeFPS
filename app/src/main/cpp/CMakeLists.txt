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
    # Jolt Physics v5.7.0, pinned to its immutable source commit.
    GIT_TAG cf16769bb0ede9c45d57d06068ff0689e9702f5c
    GIT_SHALLOW FALSE
)
set(MESHOPT_BUILD_DEMO OFF CACHE BOOL "" FORCE)
set(MESHOPT_BUILD_GLTFPACK OFF CACHE BOOL "" FORCE)
set(MESHOPT_BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(MESHOPT_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    meshoptimizer
    GIT_REPOSITORY https://github.com/zeux/meshoptimizer.git
    GIT_TAG v1.3
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(meshoptimizer)

# BehaviorTree.CPP is used only for high-level NPC decision selection.
# Keep it static and disable optional tooling/logging to minimize Android cost.
set(BTCPP_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(BTCPP_BUILD_TOOLS OFF CACHE BOOL "" FORCE)
set(BTCPP_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(BTCPP_GROOT_INTERFACE OFF CACHE BOOL "" FORCE)
set(BTCPP_SQLITE_LOGGING OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    BehaviorTreeCPP
    GIT_REPOSITORY https://github.com/BehaviorTree/BehaviorTree.CPP.git
    GIT_TAG 4a4d1ca18c2fba690e950ec2ef0a883c49162346
    GIT_SHALLOW FALSE
)
FetchContent_MakeAvailable(BehaviorTreeCPP)

set(RECASTNAVIGATION_DEMO OFF CACHE BOOL "" FORCE)
set(RECASTNAVIGATION_TESTS OFF CACHE BOOL "" FORCE)
set(RECASTNAVIGATION_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    RecastNavigation
    GIT_REPOSITORY https://github.com/recastnavigation/recastnavigation.git
    GIT_TAG v1.6.0
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(RecastNavigation)

FetchContent_GetProperties(JoltPhysics)
if(NOT joltphysics_POPULATED)
    FetchContent_Populate(JoltPhysics)
endif()
add_subdirectory(${joltphysics_SOURCE_DIR}/Build ${joltphysics_BINARY_DIR})
# Keep native gameplay and Jolt optimized even in the debuggable CI APK.
# Debug's default -O0 adds avoidable CPU cost and frame-time variance.
if(TARGET Jolt)
    target_compile_options(Jolt PRIVATE -O2)
endif()
add_library(reactor_native SHARED reactor_native.cpp cheat_console.cpp glb_models.cpp glb_geometry_scan.cpp landscape.cpp vrm_loader.cpp physics_world.cpp building_system.cpp building_world.cpp animal_ai.cpp animal_behavior_tree.cpp)
target_include_directories(reactor_native PRIVATE third_party/vrm)
target_compile_features(reactor_native PRIVATE cxx_std_17)
target_compile_options(reactor_native PRIVATE -O2 -Wall -Wextra -Wno-unused-parameter)
find_library(log-lib log)
find_library(gles-lib GLESv3)
find_library(jnigraphics-lib jnigraphics)
target_link_libraries(reactor_native PRIVATE ${log-lib} ${gles-lib} ${jnigraphics-lib} Jolt meshoptimizer Recast Detour DetourCrowd BT::behaviortree_cpp)
