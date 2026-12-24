cmake_minimum_required(VERSION 3.22.1)
project(reactor_npc_ai_tests LANGUAGES C CXX)

include(FetchContent)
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

set(REACTOR_CPP ${CMAKE_CURRENT_LIST_DIR}/../../app/src/main/cpp)
set(REACTOR_TEST_CPP ${CMAKE_CURRENT_LIST_DIR}/../../app/src/test/cpp)

add_executable(animal_ai_policy_test
    ${REACTOR_CPP}/animal_ai.cpp
    ${REACTOR_TEST_CPP}/animal_ai_test.cpp
)
target_include_directories(animal_ai_policy_test PRIVATE ${REACTOR_CPP})
target_compile_features(animal_ai_policy_test PRIVATE cxx_std_17)

add_executable(animal_behavior_tree_test
    ${REACTOR_CPP}/animal_ai.cpp
    ${REACTOR_CPP}/animal_behavior_tree.cpp
    ${REACTOR_TEST_CPP}/animal_behavior_tree_test.cpp
)
target_include_directories(animal_behavior_tree_test PRIVATE ${REACTOR_CPP})
target_compile_features(animal_behavior_tree_test PRIVATE cxx_std_17)
target_link_libraries(animal_behavior_tree_test PRIVATE BT::behaviortree_cpp)

enable_testing()
add_test(NAME animal_ai_policy_test COMMAND animal_ai_policy_test)
add_test(NAME animal_behavior_tree_test COMMAND animal_behavior_tree_test)
