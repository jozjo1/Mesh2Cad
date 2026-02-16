#!/bin/bash
# Mesh2Cad Build Script for Linux/macOS

set -e

echo "============================================"
echo " Mesh2Cad Build Script"
echo "============================================"

# Check prerequisites
if ! command -v cmake &> /dev/null; then
    echo "ERROR: cmake not found"
    echo "Install: sudo apt install cmake (Ubuntu) or brew install cmake (macOS)"
    exit 1
fi

if [ -z "$VCPKG_ROOT" ]; then
    echo "ERROR: VCPKG_ROOT not set"
    echo "Install: git clone https://github.com/microsoft/vcpkg && ./vcpkg/bootstrap-vcpkg.sh"
    echo "Then: export VCPKG_ROOT=/path/to/vcpkg"
    exit 1
fi

echo "CMake: OK"
echo "vcpkg: $VCPKG_ROOT"

# Configure
echo ""
echo "Configuring..."
cmake --preset linux-x64-debug

# Build
echo ""
echo "Building..."
cmake --build build/linux-x64-debug -j$(nproc)

echo ""
echo "============================================"
echo " Build successful!"
echo " GUI:  build/linux-x64-debug/src/gui/mesh2cad"
echo " CLI:  build/linux-x64-debug/src/cli/mesh2cad_cli"
echo "============================================"
