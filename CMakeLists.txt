cmake_minimum_required(VERSION 3.21)

# vcpkg toolchain must be set before project()
if(DEFINED ENV{VCPKG_ROOT} AND NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE
        "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake"
        CACHE STRING "")
endif()

project(Mesh2Cad
    VERSION 0.1.0
    LANGUAGES CXX
    DESCRIPTION "3D Mesh to Parametric CAD STEP Converter"
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Qt MOC/UIC/RCC automation
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Options
option(M2C_BUILD_GUI "Build the Qt GUI application" ON)
option(M2C_BUILD_CLI "Build the command-line tool" ON)
option(M2C_BUILD_TESTS "Build unit and integration tests" ON)
option(M2C_USE_PCL "Use Point Cloud Library for RANSAC detection" OFF)
option(M2C_USE_CGAL "Use CGAL for mesh segmentation" OFF)

# Find dependencies
find_package(OpenCASCADE CONFIG REQUIRED)
find_package(assimp CONFIG REQUIRED)
find_package(Eigen3 CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)
find_package(OpenMP)

if(M2C_USE_PCL)
    find_package(PCL CONFIG REQUIRED COMPONENTS common sample_consensus segmentation
                 features filters surface)
    add_compile_definitions(M2C_HAS_PCL)
endif()

if(M2C_USE_CGAL)
    find_package(CGAL CONFIG REQUIRED)
    add_compile_definitions(M2C_HAS_CGAL)
endif()

if(M2C_BUILD_GUI)
    find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets OpenGLWidgets Concurrent)
endif()

# Custom CMake modules
list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")

# Core library (no GUI dependencies)
add_subdirectory(src/core)

# GUI application
if(M2C_BUILD_GUI)
    add_subdirectory(src/gui)
endif()

# CLI application
if(M2C_BUILD_CLI)
    add_subdirectory(src/cli)
endif()

# Tests
if(M2C_BUILD_TESTS)
    enable_testing()
    find_package(GTest CONFIG REQUIRED)
    add_subdirectory(tests)
endif()
