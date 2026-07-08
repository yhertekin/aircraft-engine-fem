cmake_minimum_required(VERSION 3.20)
project(AircraftEngineFEM VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Eigen3 REQUIRED NO_MODULE)
find_package(HDF5 REQUIRED COMPONENTS CXX)
find_package(GTest REQUIRED)
find_package(Boost REQUIRED COMPONENTS program_options)

add_executable(fem_solver src/main.cpp)

target_include_directories(fem_solver PRIVATE
    src/
    ${HDF5_INCLUDE_DIRS}
)

target_link_libraries(fem_solver PRIVATE
    Eigen3::Eigen
    ${HDF5_CXX_LIBRARIES}
    Boost::program_options

)

add_executable(fem_tests tests/test_fem.cpp tests/test_fem_2d.cpp tests/test_fem_3d.cpp)

target_include_directories(fem_tests PRIVATE
    src/
    ${HDF5_INCLUDE_DIRS}
)

target_link_libraries(fem_tests PRIVATE
    Eigen3::Eigen
    ${HDF5_CXX_LIBRARIES}
    GTest::GTest
    GTest::Main
)

enable_testing()
add_test(NAME FEMThermalTests COMMAND fem_tests)