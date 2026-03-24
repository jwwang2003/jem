# JEM Quick Start Guide

## 1. Clone SubmodulesDependencies

If you have git initialized:
```bash
cd /home/wjw/workspace/jem
git submodule update --init --recursive
```

If not using git, manually clone:
```bash
cd third_party

# Clone ImGui
git clone https://github.com/ocornut/imgui.git

# Clone GLAD
git clone https://github.com/Dav1dde/glad.git

cd ..
```

## 2. Install System Dependencies

### On Ubuntu/Debian:
```bash
sudo apt-get install -y libglfw3-dev libassimp-dev libglm-dev libeigen3-dev libyaml-cpp-dev libgl1-mesa-dev cmake build-essential
```

### On macOS:
```bash
brew install glfw assimp glm eigen yaml-cpp cmake
```

## 3. Build the Project

### Option A: Use the setup script (recommended)
```bash
chmod +x setup.sh
./setup.sh
```

### Option B: Manual build
```bash
mkdir build
cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . -j4
```

## 4. Run the Viewer

```bash
# Run with default model
./build/bin/jem_viewer

# Run with a specific model
./build/bin/jem_viewer /path/to/your/model.obj
```

## File Structure After Setup

```
jem/
├── CMakeLists.txt              # Build configuration
├── README.md                   # Full documentation
├── setup.sh                    # Automated setup script
├── .gitignore                  # Git ignore rules
├── .gitmodules                 # Git submodule configuration
│
├── include/
│   └── SimpleObjViewer.hh      # Main viewer declaration
│
├── src/
│   ├── main.cc                 # Application entry point
│   └── SimpleObjViewer.cc      # Implementation
│
├── third_party/                # External libraries
│   ├── imgui/                  # ImGui (UI framework)
│   └── glad/                   # GLAD (OpenGL loader)
│
├── assets/                     # Sample models (optional)
│
└── build/                      # Build output (created by cmake)
    ├── bin/
    │   └── jem_viewer          # Executable
    └── lib/                    # Libraries
```

## Troubleshooting

### CMake can't find packages in Ubuntu
```bash
# Try specifying include/lib paths
cmake .. -DCMAKE_PREFIX_PATH=/usr/lib/x86_64-linux-gnu
```

### Build fails with missing glad.h or imgui.h
Make sure submodules are initialized:
```bash
git submodule update --init --recursive
```

Or manually clone them in third_party/

### OpenGL version error
- Check your graphics driver is up to date
- Verify OpenGL 3.3+ support: `glxinfo | grep "OpenGL version"`

## Next Steps

1. Load your first OBJ model
2. Explore the ImGui config panel (see Features in README.md)
3. Customize camera controls if needed (in include/SimpleObjViewer.hh)
4. Add new features like:
   - Texture support
   - PBR rendering
   - Animation playback
   - Export functionality

## Key Controls

| Control | Action |
|---------|--------|
| Left Mouse Drag | Rotate (orbit) |
| W / S | Zoom in/out |
| ESC | Exit |
| ImGui Panel | Adjust all settings |

Enjoy using JEM! 🎨
