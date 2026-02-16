@echo off
REM Mesh2Cad Build Script for Windows
REM Requires: Visual Studio 2022, CMake, vcpkg

echo ============================================
echo  Mesh2Cad Build Script
echo ============================================

REM Check prerequisites
where cmake >nul 2>&1
if %errorlevel% neq 0 (
    echo ERROR: cmake not found in PATH
    echo Install from: https://cmake.org/download/
    exit /b 1
)

if not defined VCPKG_ROOT (
    echo ERROR: VCPKG_ROOT environment variable not set
    echo Install vcpkg: git clone https://github.com/microsoft/vcpkg
    echo Then: set VCPKG_ROOT=C:\path\to\vcpkg
    exit /b 1
)

echo CMake: OK
echo vcpkg: %VCPKG_ROOT%

REM Configure
echo.
echo Configuring (this may take a while on first run as vcpkg installs dependencies)...
cmake --preset windows-x64-release
if %errorlevel% neq 0 (
    echo Configuration failed!
    exit /b 1
)

REM Build
echo.
echo Building...
cmake --build build/windows-x64-release --config Release -j %NUMBER_OF_PROCESSORS%
if %errorlevel% neq 0 (
    echo Build failed!
    exit /b 1
)

echo.
echo ============================================
echo  Build successful!
echo  GUI:  build\windows-x64-release\src\gui\Release\mesh2cad.exe
echo  CLI:  build\windows-x64-release\src\cli\Release\mesh2cad_cli.exe
echo ============================================
