cmake_minimum_required(VERSION 3.20)
project(RevASimulation LANGUAGES CXX)

add_library(RevASimulation STATIC src/SimulationClock.cpp)
target_include_directories(RevASimulation PUBLIC include)
target_compile_features(RevASimulation PUBLIC cxx_std_20)
set_target_properties(RevASimulation PROPERTIES CXX_EXTENSIONS OFF)

include(CTest)
if(BUILD_TESTING)
    add_executable(SimulationClockTests tests/SimulationClockTests.cpp)
    target_link_libraries(SimulationClockTests PRIVATE RevASimulation)
    add_test(NAME SimulationClock COMMAND SimulationClockTests)
endif()
