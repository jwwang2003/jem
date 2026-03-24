# JEM - Simple OBJ Viewer

A lightweight, standalone OpenGL-based OBJ file viewer with intuitive camera controls and an ImGui configuration panel.

## Features

- **Load and display OBJ files** with Assimp support
- **Camera controls:**
  - Orbit mode: Rotate around model with mouse
  - Free mode: FPS-style camera movement
  - W/S: Zoom in/out (orbit mode)
  - Left mouse drag: Rotate view
- **ImGui config panel** for real-time adjustments:
  - Toggle wireframe, axes, grid display
  - Quick view buttons (Front, Left, Top)
  - Camera parameter adjustment
  - Model transform controls (position, rotation, scale)
  - Color picker for model color
- **Keyboard shortcuts:**
  - ESC: Exit application
  - View preset buttons: Front/Left/Top

## Requirements

### System Dependencies

- OpenGL 3.3+
- CMake 3.18+
- C++17 compiler

### Required Libraries

- **glfw3** - Window and input handling
- **OpenGL** - Graphics API
- **Assimp** - 3D model loading
- **GLM** - Mathematics library
- **Eigen3** - Linear algebra
- **yaml-cpp** - Configuration parsing

### Optional Third-party Code

- **glad** - OpenGL loader (included in third_party/)
- **imgui** - UI framework (included in third_party/)

## Installation

### Ubuntu/Debian

```bash
sudo apt-get update
sudo apt-get install -y \
    libglfw3-dev \
    libassimp-dev \
    libglm-dev \
    libeigen3-dev \
    libyaml-cpp-dev \
    libgl1-mesa-dev \
    cmake \
    build-essential
```

### macOS

```bash
brew install glfw assimp glm eigen yaml-cpp cmake
```

### Windows

Use vcpkg or compile from source for the above dependencies.

## Building

### Clone and Setup

```bash
cd /home/wjw/workspace/jem

# Initialize submodules (for imgui and glad)
git submodule update --init --recursive
```

### Build

```bash
mkdir build
cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . -j4
```

### Run

```bash
# Run viewer
./bin/jem_viewer

# Run with custom model
./bin/jem_viewer /path/to/model.obj
```

## Project Structure

```
jem/
├── CMakeLists.txt              # Build configuration
├── include/
│   └── SimpleObjViewer.hh      # Main viewer classes
├── src/
│   ├── main.cc                 # Application entry point
│   └── SimpleObjViewer.cc      # Implementation
├── assets/                     # Test models (optional)
├── build/                      # Build directory (created by cmake)
└── third_party/
    ├── glad/                   # OpenGL loader
    └── imgui/                  # UI framework
```

## Usage

### Command Line

```bash
./jem_viewer                    # Run with default model
./jem_viewer assets/bunny.obj   # Run with specific model
```

### In-app Controls

#### Mouse

- **Left click + drag**: Rotate camera (orbit mode)
- **Scroll wheel**: Zoom (when in orbit mode)

#### Keyboard

- **W/S**: Zoom in/out (orbit mode) or forward/backward (free mode)
- **ESC**: Exit application

#### ImGui Panel

- **View Options**: Toggle axes, grid, wireframe
- **Quick Views**: Front, Left, Top camera angles
- **Camera Settings**: Adjust movement speed, sensitivity, FOV
- **Model Transform**: Modify position, rotation, scale, color

## Configuration

All settings can be adjusted through the ImGui panel:

- **Camera Speed**: Move camera faster/slower
- **Mouse Sensitivity**: Adjust mouse look/rotation sensitivity
- **FOV**: Field of view adjustment
- **Orbit Distance**: Distance from camera to target in orbit mode
- **Wireframe**: Toggle between solid and wireframe rendering
- **Coordinate Axes**: Show/hide XYZ axes for reference

## Supported Formats

- OBJ files (.obj) with normals and indices
- Automatically handles vertex data, normals, and quads (triangulated)

Models are loaded using Assimp, which also supports:
- FBX, DAE, BLEND, 3DS, and many other formats

(Edit Assets.cpp if you want to extend support beyond OBJ)

## Architecture

### Core Classes

1. **SimpleCamera** - Camera with orbit and free modes
2. **SimpleModel** - Loads OBJ files, manages GPU buffers, rendering
3. **SimpleObjViewer** - Main application, coordinates camera/model rendering and UI

### Rendering

- OpenGL 3.3+ Core Profile
- Automatic lighting with Phong-style shading
- Wireframe toggle support
- Normal-based rendering

## Performance

- Efficient GPU buffer management
- Wireframe rendering for inspection
- VSync enabled by default
- FPS counter in console

## Troubleshooting

### Build Issues

**Missing dependencies**
```bash
# Check if all packages are installed
pkg-config --list-all | grep -E 'glfw|assimp|glm|eigen'
```

**CMake can't find packages**
```bash
# Reinstall dependencies or set CMake prefix path
cmake .. -DCMAKE_PREFIX_PATH=/usr/local
```

### Runtime Issues

**OpenGL version too old**
- Ensure your graphics card supports OpenGL 3.3+
- Update graphics drivers

**Model not loading**
- Check file path is correct
- Verify OBJ file is valid (open in another viewer)
- Check console for error messages

## Contributing

Feel free to extend this viewer with:
- Additional file format support
- Advanced lighting models
- Texture support
- Animation playback
- Model export functionality

## License

MIT License - See LICENSE file

## See Also

- [biulab-ipass](https://github.com/ElonKou/biulab-ipass) - The larger framework this viewer is inspired by
- [OpenGL](https://www.opengl.org/) - Graphics API documentation
- [ImGui](https://github.com/ocornut/imgui) - UI framework
