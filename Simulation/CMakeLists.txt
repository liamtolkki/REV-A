cmake_minimum_required(VERSION 3.20)
project(RevASimulation LANGUAGES CXX)

add_library(RevASimulation STATIC
    src/Inventory.cpp
    src/Construction.cpp
    src/Equipment.cpp
    src/Simulation.cpp
    src/SimulationClock.cpp
)
target_include_directories(RevASimulation PUBLIC include)
target_compile_features(RevASimulation PUBLIC cxx_std_20)
set_target_properties(RevASimulation PROPERTIES CXX_EXTENSIONS OFF)

include(CTest)
if(BUILD_TESTING)
    foreach(test IN ITEMS SimulationClock Inventory Gathering Crafting Replay Harvesting SnapshotValidation Construction Equipment)
        add_executable(${test}Tests tests/${test}Tests.cpp)
        target_link_libraries(${test}Tests PRIVATE RevASimulation)
        add_test(NAME ${test} COMMAND ${test}Tests)
    endforeach()
endif()
