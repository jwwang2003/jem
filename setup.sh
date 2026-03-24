#!/bin/bash

set -e

# Color codes for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

echo -e "${GREEN}JEM Build Setup Script${NC}"
echo "======================="
echo ""

# Check system
if [[ "$OSTYPE" == "linux-gnu"* ]]; then
    OS="Linux"
    PKG_MANAGER="apt-get"
elif [[ "$OSTYPE" == "darwin"* ]]; then
    OS="macOS"
    PKG_MANAGER="brew"
else
    OS="Unknown"
    PKG_MANAGER="unknown"
fi

echo -e "${YELLOW}Detected OS: $OS${NC}"

# Step 1: Check and install dependencies
echo ""
echo -e "${YELLOW}Step 1: Checking dependencies...${NC}"

if [ "$OS" = "Linux" ]; then
    echo "Installing dependencies on Linux..."
    sudo apt-get update
    sudo apt-get install -y \
        libglfw3-dev \
        libassimp-dev \
        libglm-dev \
        libeigen3-dev \
        libyaml-cpp-dev \
        libgl1-mesa-dev \
        cmake \
        build-essential \
        git
elif [ "$OS" = "macOS" ]; then
    echo "Installing dependencies on macOS..."
    if ! command -v brew &> /dev/null; then
        echo -e "${RED}Homebrew not found. Please install it first: https://brew.sh${NC}"
        exit 1
    fi
    brew install glfw assimp glm eigen yaml-cpp cmake
else
    echo -e "${RED}Unsupported OS. Please install dependencies manually.${NC}"
    exit 1
fi

echo -e "${GREEN}Dependencies installed/verified${NC}"

# Step 2: Initialize submodules
echo ""
echo -e "${YELLOW}Step 2: Initializing submodules...${NC}"

if [ -d ".git" ]; then
    git submodule update --init --recursive
    echo -e "${GREEN}Submodules initialized${NC}"
else
    echo -e "${YELLOW}Warning: Not a git repository. Please manually clone imgui and glad into third_party/${NC}"
    echo "Expected structure:"
    echo "  third_party/imgui/"
    echo "  third_party/glad/"
fi

# Step 3: Create build directory
echo ""
echo -e "${YELLOW}Step 3: Creating build directory...${NC}"

if [ -d "build" ]; then
    echo "Build directory already exists. Cleaning..."
    rm -rf build
fi

mkdir build
cd build

# Step 4: Configure with CMake
echo ""
echo -e "${YELLOW}Step 4: Configuring with CMake...${NC}"

cmake .. -DCMAKE_BUILD_TYPE=Release -DCMAKE_EXPORT_COMPILE_COMMANDS=ON

# Step 5: Build
echo ""
echo -e "${YELLOW}Step 5: Building...${NC}"

if command -v nproc &> /dev/null; then
    JOBS=$(nproc)
else
    JOBS=4
fi

cmake --build . -j${JOBS}

echo ""
echo -e "${GREEN}Build complete!${NC}"
echo ""
echo -e "${GREEN}To run JEM:${NC}"
echo "  ./bin/jem_viewer"
echo "  ./bin/jem_viewer /path/to/model.obj"
echo ""
