cmake_minimum_required(VERSION 3.24)
project(EpiSim LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
option(EPISIM_DESKTOP "Build the raylib application" ON)

add_library(epi_core
    src/structures/PointQuadtree.cpp
    src/simulation/ContactSearch.cpp
    src/simulation/Simulation.cpp
    src/simulation/Response.cpp
)
target_include_directories(epi_core PUBLIC src)

enable_testing()
add_executable(epi_tests tests/SimulationTests.cpp)
target_link_libraries(epi_tests PRIVATE epi_core)
add_test(NAME simulation COMMAND epi_tests)

if(EPISIM_DESKTOP)
    include(FetchContent)
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
    FetchContent_Declare(raylib
        URL https://codeload.github.com/raysan5/raylib/zip/refs/tags/5.5
        URL_HASH SHA256=00e8a7c85f7a5221e56ee8e4e1c6642b773eae73d29379a91c8ac5149e803f42)
    FetchContent_MakeAvailable(raylib)
    add_library(epi_ui src/ui/Dashboard.cpp src/ui/Field.cpp src/ui/FieldView.cpp src/ui/Controls.cpp)
    target_link_libraries(epi_ui PUBLIC epi_core raylib)
    add_executable(EpiSim src/main.cpp)
    target_link_libraries(EpiSim PRIVATE epi_ui)
    add_executable(ui_checks tests/DashboardTests.cpp)
    target_link_libraries(ui_checks PRIVATE epi_ui)
    if(MSVC)
        target_link_options(EpiSim PRIVATE /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup)
    endif()
endif()
