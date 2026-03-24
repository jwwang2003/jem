cmake_minimum_required(VERSION 3.18)
project(JEM LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ==================== Build Configuration ====================
set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Build type")
set(CMAKE_CXX_FLAGS_DEBUG "-O0 -g")
set(CMAKE_CXX_FLAGS_RELEASE "-O3")

# ==================== Output Directories ====================
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/lib)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/bin)

# ==================== Find Dependencies ====================
find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)
# find_package(Assimp REQUIRED)
find_package(Eigen3 REQUIRED)
find_package(glm REQUIRED)
find_package(yaml-cpp REQUIRED)

# Assimp
set(ASSIMP_TARGET "")
find_package(assimp CONFIG QUIET)
if(assimp_FOUND)
    if(TARGET assimp::assimp)
        set(ASSIMP_TARGET assimp::assimp)
    elseif(TARGET assimp)
        set(ASSIMP_TARGET assimp)
    endif()
endif()

if(NOT ASSIMP_TARGET)
    find_package(Assimp CONFIG QUIET)
    if(Assimp_FOUND)
        if(TARGET assimp::assimp)
            set(ASSIMP_TARGET assimp::assimp)
        elseif(TARGET assimp)
            set(ASSIMP_TARGET assimp)
        elseif(DEFINED ASSIMP_LIBRARIES)
            set(ASSIMP_TARGET ${ASSIMP_LIBRARIES})
        endif()
    endif()
endif()

if(NOT ASSIMP_TARGET)
    message(FATAL_ERROR
        "Could not find Assimp. On Ubuntu try:\n"
        "  sudo apt install libassimp-dev\n"
        "and configure with:\n"
        "  cmake -S . -B build -DAssimp_DIR=/usr/lib/x86_64-linux-gnu/cmake/assimp"
    )
endif()

# Optional: try to use biulab's render library if available
# If not found, we'll compile our own minimal render system
find_package(biulab QUIET)

# ==================== Compiler Flags ====================
add_compile_options(-Wall -Wformat)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wno-uninitialized -Wno-array-bounds -Wno-unknown-pragmas)
endif()

# ==================== ImGui Setup ====================
set(IMGUI_DIR "${PROJECT_SOURCE_DIR}/3rdParty/imgui")
if(EXISTS ${IMGUI_DIR})
    set(IMGUI_SOURCES
        ${IMGUI_DIR}/imgui.cpp
        ${IMGUI_DIR}/imgui_demo.cpp
        ${IMGUI_DIR}/imgui_draw.cpp
        ${IMGUI_DIR}/imgui_tables.cpp
        ${IMGUI_DIR}/imgui_widgets.cpp
        ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
        ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
    )
else()
    message(STATUS "ImGui directory not found. Please run: git submodule update --init --recursive")
    set(IMGUI_SOURCES "")
endif()

# ==================== GLAD Setup ====================
set(GLAD_DIR "${PROJECT_SOURCE_DIR}/3rdParty/glad")
if(EXISTS ${GLAD_DIR})
    # Create GLAD static library
    add_library(glad STATIC
        ${GLAD_DIR}/src/glad.c
    )
    target_include_directories(glad PUBLIC
        ${GLAD_DIR}/include
    )
    target_link_libraries(glad PUBLIC OpenGL::GL)
    set(GLAD_TARGET glad)
    message(STATUS "GLAD configured from ${GLAD_DIR}")
else()
    message(WARNING "GLAD directory not found at ${GLAD_DIR}")
    set(GLAD_TARGET "")
endif()

# ==================== Source Files ====================
set(JEM_SOURCES
    src/main.cc
    src/SimpleObjViewer.cc
)

set(JEM_HEADERS
    include/SimpleObjViewer.hh
)

# Include common biulab render files if available
if(biulab_FOUND)
    # Use biulab's render library directly
    message(STATUS "Using biulab render library")
    set(RENDER_LIBS biulab_frame)
else()
    # Copy minimal render headers from biulab or use simplified versions
    message(STATUS "Building with minimal render system")
    set(JEM_SOURCES ${JEM_SOURCES}
        # Core render files can be added here if needed
    )
    set(RENDER_LIBS "")
endif()

# ==================== Executable ====================
add_executable(jem_viewer ${JEM_SOURCES} ${IMGUI_SOURCES})

# ==================== Include Directories ====================
target_include_directories(jem_viewer PRIVATE
    ${PROJECT_SOURCE_DIR}/include
    ${OPENGL_INCLUDE_DIR}
)

if(EXISTS ${GLAD_DIR})
    target_include_directories(jem_viewer PRIVATE
        ${GLAD_DIR}/include
    )
endif()

if(EXISTS ${IMGUI_DIR})
    target_include_directories(jem_viewer PRIVATE
        ${IMGUI_DIR}
        ${IMGUI_DIR}/backends
    )
endif()

# ==================== Link Libraries ====================
target_link_libraries(jem_viewer PRIVATE
    OpenGL::GL
    glfw
    assimp
    Eigen3::Eigen
    glm::glm
    yaml-cpp
    pthread
    dl
    ${GLAD_TARGET}
    ${RENDER_LIBS}
)

# Platform-specific linking
if(APPLE)
    target_link_libraries(jem_viewer PRIVATE "-framework OpenGL")
endif()

# ==================== Installation ====================
install(TARGETS jem_viewer
    RUNTIME DESTINATION bin
)

install(DIRECTORY assets 
    DESTINATION share/jem 
    OPTIONAL
)

message(STATUS "JEM project configured successfully")
message(STATUS "Build with: cmake --build build")
message(STATUS "Run with: ./build/bin/jem_viewer")
