#include "SimpleObjViewer.hh"

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"

#include <iostream>
#include <string>

// Global state for GLFW callbacks
static int g_window_width = 1280;
static int g_window_height = 720;

void framebuffer_size_callback(GLFWwindow*, int width, int height) {
    g_window_width = width;
    g_window_height = height;
    glViewport(0, 0, width, height);
}

int main(int argc, char* argv[]) {
    // ==================== GLFW Setup ====================
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    GLFWwindow* window = glfwCreateWindow(
        g_window_width,
        g_window_height,
        "JEM - Simple OBJ Viewer",
        nullptr,
        nullptr
    );

    if (!window) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSwapInterval(1); // Enable vsync

    // ==================== GLAD Setup ====================
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD" << std::endl;
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    std::cout << "OpenGL Version: " << glGetString(GL_VERSION) << std::endl;
    std::cout << "GLSL Version: " << glGetString(GL_SHADING_LANGUAGE_VERSION) << std::endl;

    glViewport(0, 0, g_window_width, g_window_height);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);

    // ==================== ImGui Setup ====================
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();

    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    // -------------------- Larger UI scaling --------------------
    // Good default for 1080p / high-DPI-ish displays.
    ImGuiStyle& style = ImGui::GetStyle();
    style.ScaleAllSizes(1.35f);
    io.FontGlobalScale = 2.0f;

    // Optional: make window rounding/borders a bit more visible after scaling.
    style.WindowRounding = 6.0f;
    style.FrameRounding = 4.0f;
    style.ScrollbarSize = 18.0f;

    // Load default model if provided as argument
    std::string default_model = "/home/wjw/workspace/jem/data/assets/models/monkey.obj";
    if (argc > 1) {
        default_model = argv[1];
    }

    // ==================== Main App Scope ====================
    // Keep viewer inside a nested scope so it is destroyed BEFORE ImGui/GLFW shutdown.
    {
        SimpleObjViewer viewer;
        viewer.Init(g_window_width, g_window_height);

        if (!viewer.LoadModel(default_model)) {
            std::cerr << "Failed to load model: " << default_model << std::endl;
        }

        double last_frame_time = glfwGetTime();
        int frame_count = 0;
        double fps_update_time = 0.0;

        while (!glfwWindowShouldClose(window)) {
            double current_time = glfwGetTime();
            double delta_time = current_time - last_frame_time;
            last_frame_time = current_time;

            frame_count++;
            fps_update_time += delta_time;
            if (fps_update_time >= 1.0) {
                std::cout << "FPS: " << frame_count << std::endl;
                frame_count = 0;
                fps_update_time = 0.0;
            }

            glfwPollEvents();

            if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
                glfwSetWindowShouldClose(window, true);
            }

            // ==================== Update ====================
            viewer.Update(window, static_cast<float>(delta_time));

            // ==================== Render scene ====================
            glClearColor(0.08f, 0.08f, 0.10f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            viewer.Draw(viewer.shader_program);

            // ==================== ImGui ====================
            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            ImGui::NewFrame();

            viewer.DrawUI();

            ImGui::Render();
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

            glfwSwapBuffers(window);
        }
    } // viewer is destroyed here, while OpenGL context is still alive

    std::cout << "JEM Viewer closed successfully" << std::endl;

    // ==================== Cleanup ====================
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}