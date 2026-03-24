#include "SimpleObjViewer.hh"
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <fstream>
#include <sstream>
#include <unordered_map>

#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"

// ==================== SimpleModel Implementation ====================

SimpleModel::SimpleModel() = default;

SimpleModel::~SimpleModel() {
    ClearGPU();
}

void SimpleModel::ClearGPU() {
    if (ebo != 0) {
        glDeleteBuffers(1, &ebo);
        ebo = 0;
    }
    if (vbo != 0) {
        glDeleteBuffers(1, &vbo);
        vbo = 0;
    }
    if (vao != 0) {
        glDeleteVertexArrays(1, &vao);
        vao = 0;
    }
}

bool SimpleModel::LoadOBJ(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Failed to open OBJ file: " << path << std::endl;
        return false;
    }

    vertices.clear();
    normals.clear();
    indices.clear();

    std::vector<glm::vec3> temp_vertices;
    std::vector<glm::vec3> temp_normals;
    std::unordered_map<std::string, unsigned int> vertex_map;

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;

        std::istringstream iss(line);
        std::string prefix;
        iss >> prefix;

        if (prefix == "v") {
            float x, y, z;
            iss >> x >> y >> z;
            temp_vertices.push_back(glm::vec3(x, y, z));
        } else if (prefix == "vn") {
            float x, y, z;
            iss >> x >> y >> z;
            temp_normals.push_back(glm::normalize(glm::vec3(x, y, z)));
        } else if (prefix == "f") {
            std::string vertex_str;
            int face_vertex_count = 0;
            std::vector<unsigned int> face_indices;

            while (iss >> vertex_str && face_vertex_count < 3) {
                unsigned int v_idx = 0, vn_idx = 0;
                size_t slash1 = vertex_str.find('/');

                if (slash1 != std::string::npos) {
                    v_idx = std::stoi(vertex_str.substr(0, slash1)) - 1;
                    size_t slash2 = vertex_str.find('/', slash1 + 1);
                    if (slash2 != std::string::npos) {
                        vn_idx = std::stoi(vertex_str.substr(slash2 + 1)) - 1;
                    }
                } else {
                    v_idx = std::stoi(vertex_str) - 1;
                }

                if (v_idx < temp_vertices.size()) {
                    vertices.push_back(temp_vertices[v_idx]);
                    if (vn_idx < temp_normals.size()) {
                        normals.push_back(temp_normals[vn_idx]);
                    } else {
                        normals.push_back(glm::vec3(0.0f, 1.0f, 0.0f));
                    }
                    indices.push_back(vertices.size() - 1);
                    face_indices.push_back(vertices.size() - 1);
                    face_vertex_count++;
                }
            }

            // Handle quads by triangulating
            if (face_vertex_count == 4) {
                indices.push_back(face_indices[0]);
                indices.push_back(face_indices[2]);
                indices.push_back(face_indices[3]);
            }
        }
    }

    file.close();

    if (vertices.empty() || indices.empty()) {
        std::cerr << "No geometry data found in OBJ file" << std::endl;
        return false;
    }

    std::cout << "Loaded OBJ: " << path << " (" << vertices.size() << " vertices, "
              << indices.size() << " indices)" << std::endl;

    file_path = path;
    SetupMesh();
    return true;
}

void SimpleModel::SetupMesh() {
    ClearGPU();

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);

    glBindVertexArray(vao);

    // Create combined vertex data
    std::vector<float> vertex_data;
    for (size_t i = 0; i < vertices.size(); ++i) {
        vertex_data.push_back(vertices[i].x);
        vertex_data.push_back(vertices[i].y);
        vertex_data.push_back(vertices[i].z);

        if (i < normals.size()) {
            vertex_data.push_back(normals[i].x);
            vertex_data.push_back(normals[i].y);
            vertex_data.push_back(normals[i].z);
        } else {
            vertex_data.push_back(0.0f);
            vertex_data.push_back(1.0f);
            vertex_data.push_back(0.0f);
        }
    }

    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, vertex_data.size() * sizeof(float), vertex_data.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    // Position attribute
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Normal attribute
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);

    index_count = indices.size();
}

void SimpleModel::UpdateGPU() {
    // Rebuild mesh if needed
    if (vao == 0) {
        SetupMesh();
    }
}

void SimpleModel::Draw(unsigned int shader_program) {
    if (vao == 0 || index_count == 0) return;
    if (!visible) return;

    glUseProgram(shader_program);

    glm::mat4 model_matrix = transform.GetMatrix();
    glUniformMatrix4fv(glGetUniformLocation(shader_program, "uModel"), 1, GL_FALSE, glm::value_ptr(model_matrix));
    glUniform3fv(glGetUniformLocation(shader_program, "uColor"), 1, glm::value_ptr(color));

    if (wireframe) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    }

    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, index_count, GL_UNSIGNED_INT, 0);

    if (wireframe) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }

    glBindVertexArray(0);
}

void SimpleModel::GetBounds(glm::vec3& out_center, float& out_radius) const {
    if (vertices.empty()) {
        out_center = glm::vec3(0.0f);
        out_radius = 1.0f;
        return;
    }

    glm::vec3 min_point = vertices[0];
    glm::vec3 max_point = vertices[0];

    for (const auto& v : vertices) {
        min_point = glm::min(min_point, v);
        max_point = glm::max(max_point, v);
    }

    out_center = (min_point + max_point) * 0.5f;
    out_radius = glm::length(max_point - min_point) * 0.5f;
}

// ==================== RayMarchRenderer Implementation ====================

RayMarchRenderer::~RayMarchRenderer() {
    if (vao != 0) glDeleteVertexArrays(1, &vao);
    if (vbo != 0) glDeleteBuffers(1, &vbo);
    if (shader_program != 0) glDeleteProgram(shader_program);
}

void RayMarchRenderer::SetupQuad() {
    float quad_vertices[] = {
        -1.0f,  1.0f, 0.0f,  0.0f, 1.0f,
        -1.0f, -1.0f, 0.0f,  0.0f, 0.0f,
         1.0f, -1.0f, 0.0f,  1.0f, 0.0f,
         1.0f,  1.0f, 0.0f,  1.0f, 1.0f,
    };

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad_vertices), quad_vertices, GL_STATIC_DRAW);

    // Position
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // TexCoord
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);
}

void RayMarchRenderer::SetupShaders() {
    const char* vert = R"glsl(
    #version 330 core
    layout(location = 0) in vec3 aPos;
    layout(location = 1) in vec2 aTexCoord;
    out vec2 vTexCoord;
    void main() {
        vTexCoord = aTexCoord;
        gl_Position = vec4(aPos, 1.0);
    }
    )glsl";

    const char* frag = R"glsl(
    #version 330 core
    in vec2 vTexCoord;
    
    uniform mat4 uInvView;
    uniform mat4 uInvProj;
    uniform vec3 uCamPos;
    uniform vec3 uModelCenter;
    uniform float uModelRadius;
    uniform float uMaxDistance;
    uniform int uMaxSteps;
    uniform float uSurfaceDistance;
    uniform float uStepSize;
    uniform int uRenderMode;
    
    out vec4 FragColor;
    
    // Simple sphere distance function
    float DistanceFunction(vec3 p) {
        return length(p - uModelCenter) - uModelRadius;
    }
    
    void main() {
        // Convert screen coordinates to ray
        vec3 ndc = vec3(vTexCoord * 2.0 - 1.0, 1.0);
        vec3 cam_ray = normalize((uInvView * vec4(normalize(vec3(ndc.xy, -1.0)), 0.0)).xyz);
        vec3 ray_origin = uCamPos;
        
        // Ray march
        float distance_traveled = 0.0;
        float closest_distance = uMaxDistance;
        int steps = 0;
        
        for (int i = 0; i < 256; i++) {
            if (steps >= uMaxSteps) break;
            
            vec3 current_pos = ray_origin + cam_ray * distance_traveled;
            float distance = DistanceFunction(current_pos);
            
            closest_distance = min(closest_distance, distance);
            
            if (distance < uSurfaceDistance) {
                // Hit surface
                if (uRenderMode == 0) {
                    // Solid color with lighting
                    vec3 normal = normalize(vec3(
                        DistanceFunction(current_pos + vec3(0.001, 0, 0)) - distance,
                        DistanceFunction(current_pos + vec3(0, 0.001, 0)) - distance,
                        DistanceFunction(current_pos + vec3(0, 0, 0.001)) - distance
                    ));
                    float light = max(dot(normal, normalize(vec3(1, 1, 1))), 0.2);
                    FragColor = vec4(vec3(0.8, 0.8, 0.9) * light, 1.0);
                } else if (uRenderMode == 1) {
                    // Normal visualization
                    vec3 normal = normalize(vec3(
                        DistanceFunction(current_pos + vec3(0.001, 0, 0)) - distance,
                        DistanceFunction(current_pos + vec3(0, 0.001, 0)) - distance,
                        DistanceFunction(current_pos + vec3(0, 0, 0.001)) - distance
                    ));
                    FragColor = vec4(normal * 0.5 + 0.5, 1.0);
                } else if (uRenderMode == 2) {
                    // Distance field
                    float d = length(current_pos - uModelCenter);
                    FragColor = vec4(vec3(d / uMaxDistance), 1.0);
                } else {
                    // Step count
                    float col = float(steps) / float(uMaxSteps);
                    FragColor = vec4(vec3(col), 1.0);
                }
                return;
            }
            
            distance_traveled += max(distance, 0.01) * uStepSize;
            steps++;
            
            if (distance_traveled >= uMaxDistance) break;
        }
        
        // Background / miss
        if (uRenderMode == 2) {
            float d = closest_distance / uMaxDistance;
            FragColor = vec4(vec3(d), 1.0);
        } else if (uRenderMode == 3) {
            float col = float(steps) / float(uMaxSteps);
            FragColor = vec4(vec3(col), 1.0);
        } else {
            // Sky gradient
            float t = (cam_ray.y + 1.0) * 0.5;
            vec3 sky = mix(vec3(0.2, 0.2, 0.25), vec3(0.5, 0.7, 1.0), t);
            FragColor = vec4(sky, 1.0);
        }
    }
    )glsl";

    unsigned int vert_shader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vert_shader, 1, &vert, nullptr);
    glCompileShader(vert_shader);

    int ok;
    char log[512];
    glGetShaderiv(vert_shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        glGetShaderInfoLog(vert_shader, 512, nullptr, log);
        std::cerr << "Ray march vert error: " << log << std::endl;
    }

    unsigned int frag_shader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(frag_shader, 1, &frag, nullptr);
    glCompileShader(frag_shader);

    glGetShaderiv(frag_shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        glGetShaderInfoLog(frag_shader, 512, nullptr, log);
        std::cerr << "Ray march frag error: " << log << std::endl;
    }

    shader_program = glCreateProgram();
    glAttachShader(shader_program, vert_shader);
    glAttachShader(shader_program, frag_shader);
    glLinkProgram(shader_program);

    glGetProgramiv(shader_program, GL_LINK_STATUS, &ok);
    if (!ok) {
        glGetProgramInfoLog(shader_program, 512, nullptr, log);
        std::cerr << "Ray march link error: " << log << std::endl;
    }

    glDeleteShader(vert_shader);
    glDeleteShader(frag_shader);
}

void RayMarchRenderer::Init() {
    if (vao == 0) {
        SetupQuad();
    }
    if (shader_program == 0) {
        SetupShaders();
    }
}

void RayMarchRenderer::Render(const glm::mat4& view, const glm::mat4& proj, const glm::vec3& model_center, float model_radius) {
    glUseProgram(shader_program);

    glm::mat4 inv_view = glm::inverse(view);
    glm::mat4 inv_proj = glm::inverse(proj);

    glUniformMatrix4fv(glGetUniformLocation(shader_program, "uInvView"), 1, GL_FALSE, glm::value_ptr(inv_view));
    glUniformMatrix4fv(glGetUniformLocation(shader_program, "uInvProj"), 1, GL_FALSE, glm::value_ptr(inv_proj));

    glm::vec3 cam_pos = glm::vec3(inv_view[3]);
    glUniform3fv(glGetUniformLocation(shader_program, "uCamPos"), 1, glm::value_ptr(cam_pos));
    glUniform3fv(glGetUniformLocation(shader_program, "uModelCenter"), 1, glm::value_ptr(model_center));

    glUniform1f(glGetUniformLocation(shader_program, "uModelRadius"), model_radius);
    glUniform1f(glGetUniformLocation(shader_program, "uMaxDistance"), max_distance);
    glUniform1i(glGetUniformLocation(shader_program, "uMaxSteps"), max_steps);
    glUniform1f(glGetUniformLocation(shader_program, "uSurfaceDistance"), surface_distance);
    glUniform1f(glGetUniformLocation(shader_program, "uStepSize"), step_size);
    glUniform1i(glGetUniformLocation(shader_program, "uRenderMode"), render_mode);

    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glBindVertexArray(0);
}

// ==================== SimpleObjViewer Implementation ====================

SimpleObjViewer::SimpleObjViewer() {
    camera = std::make_shared<SimpleCamera>();
    model = std::make_shared<SimpleModel>();
    ray_marcher = std::make_shared<RayMarchRenderer>();
}

void SimpleObjViewer::Init(int width, int height) {
    window_width = width;
    window_height = height;

    camera->ResetCamera();
    SetupShaders();
    ray_marcher->Init();
}

void SimpleObjViewer::SetupShaders() {
    // Vertex shader
    const char* vertex_src = R"glsl(
    #version 330 core
    layout(location = 0) in vec3 aPos;
    layout(location = 1) in vec3 aNormal;

    uniform mat4 uModel;
    uniform mat4 uView;
    uniform mat4 uProj;

    out vec3 vNormal;
    out vec3 vPos;

    void main() {
        vPos = vec3(uModel * vec4(aPos, 1.0));
        vNormal = mat3(transpose(inverse(uModel))) * aNormal;
        gl_Position = uProj * uView * vec4(vPos, 1.0);
    }
    )glsl";

    // Fragment shader
    const char* fragment_src = R"glsl(
    #version 330 core
    in vec3 vNormal;
    in vec3 vPos;

    uniform vec3 uColor;

    out vec4 FragColor;

    void main() {
        vec3 norm = normalize(vNormal);
        vec3 light_dir = normalize(vec3(1.0, 1.0, 1.0));
        float diff = max(dot(norm, light_dir), 0.2);
        vec3 result = uColor * diff;
        FragColor = vec4(result, 1.0);
    }
    )glsl";

    // Compile vertex shader
    unsigned int vertex = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertex, 1, &vertex_src, nullptr);
    glCompileShader(vertex);

    int success;
    char info_log[512];
    glGetShaderiv(vertex, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(vertex, 512, nullptr, info_log);
        std::cerr << "Vertex shader compilation failed:\n" << info_log << std::endl;
    }

    // Compile fragment shader
    unsigned int fragment = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment, 1, &fragment_src, nullptr);
    glCompileShader(fragment);

    glGetShaderiv(fragment, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(fragment, 512, nullptr, info_log);
        std::cerr << "Fragment shader compilation failed:\n" << info_log << std::endl;
    }

    // Link shaders
    shader_program = glCreateProgram();
    glAttachShader(shader_program, vertex);
    glAttachShader(shader_program, fragment);
    glLinkProgram(shader_program);

    glGetProgramiv(shader_program, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(shader_program, 512, nullptr, info_log);
        std::cerr << "Shader program linking failed:\n" << info_log << std::endl;
    }

    glDeleteShader(vertex);
    glDeleteShader(fragment);
}

bool SimpleObjViewer::LoadModel(const std::string& path) {
    if (!model->LoadOBJ(path)) {
        std::cerr << "Failed to load model: " << path << std::endl;
        return false;
    }

    model_path = path;
    model->transform.position = glm::vec3(0.0f);
    model->transform.rotation = glm::vec3(0.0f);
    model->transform.scale = glm::vec3(1.0f);

    camera->target = glm::vec3(0.0f);
    camera->distance = 20.0f;

    CalculateModelBounds();

    return true;
}

void SimpleObjViewer::CalculateModelBounds() {
    if (!model) {
        model_center = glm::vec3(0.0f);
        model_radius = 1.0f;
        return;
    }

    model->GetBounds(model_center, model_radius);
}

void SimpleObjViewer::UpdateInput(GLFWwindow* window, float delta_time) {
    if (!camera) return;

    if (ImGui::GetIO().WantCaptureMouse) return;

    // Camera movement
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
        if (camera->orbit_mode) {
            camera->distance -= camera->speed * delta_time;
            if (camera->distance < 0.1f) camera->distance = 0.1f;
        }
    }
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
        if (camera->orbit_mode) {
            camera->distance += camera->speed * delta_time;
        }
    }

    // Mouse look
    double xpos, ypos;
    glfwGetCursorPos(window, &xpos, &ypos);

    if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS) {
        if (camera->first_mouse) {
            camera->last_x = (float)xpos;
            camera->last_y = (float)ypos;
            camera->first_mouse = false;
        }

        float xoffset = (float)xpos - camera->last_x;
        float yoffset = camera->last_y - (float)ypos;

        camera->last_x = (float)xpos;
        camera->last_y = (float)ypos;

        camera->yaw += xoffset * camera->sensitivity;
        camera->pitch += yoffset * camera->sensitivity;

        if (camera->pitch > 89.0f) camera->pitch = 89.0f;
        if (camera->pitch < -89.0f) camera->pitch = -89.0f;
    } else {
        camera->first_mouse = true;
    }
}

void SimpleObjViewer::DrawCoordinateAxes() {
    if (!show_axes) return;

    glUseProgram(shader_program);

    // Create axes if not already created
    if (axes_vao == 0) {
        float axes_data[] = {
            0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f,  // X axis (red)
            2.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f,

            0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f,  // Y axis (green)
            0.0f, 2.0f, 0.0f, 0.0f, 1.0f, 0.0f,

            0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f,  // Z axis (blue)
            0.0f, 0.0f, 2.0f, 0.0f, 0.0f, 1.0f,
        };

        unsigned int axes_vbo;
        glGenVertexArrays(1, &axes_vao);
        glGenBuffers(1, &axes_vbo);

        glBindVertexArray(axes_vao);
        glBindBuffer(GL_ARRAY_BUFFER, axes_vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(axes_data), axes_data, GL_STATIC_DRAW);

        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);

        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);

        glBindVertexArray(0);
    }

    glm::mat4 identity(1.0f);
    glUniformMatrix4fv(glGetUniformLocation(shader_program, "uModel"), 1, GL_FALSE, glm::value_ptr(identity));

    glBindVertexArray(axes_vao);
    glDrawArrays(GL_LINES, 0, 6);
    glBindVertexArray(0);
}

void SimpleObjViewer::Update(GLFWwindow* window, float delta_time) {
    UpdateInput(window, delta_time);
}

void SimpleObjViewer::Draw(unsigned int shader_program) {
    if (use_ray_marching) {
        // Ray marching mode
        glm::mat4 view = camera->GetViewMatrix();
        glm::mat4 proj = glm::perspective(glm::radians(camera->fov),
                                          (float)window_width / (float)window_height, 0.1f, 100.0f);
        
        ray_marcher->Render(view, proj, model_center, model_radius);
    } else {
        // Traditional rasterization
        if (shader_program == 0) return;

        glUseProgram(shader_program);

        glm::mat4 view = camera->GetViewMatrix();
        glm::mat4 proj = glm::perspective(glm::radians(camera->fov),
                                          (float)window_width / (float)window_height, 0.1f, 100.0f);

        glUniformMatrix4fv(glGetUniformLocation(shader_program, "uView"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(shader_program, "uProj"), 1, GL_FALSE, glm::value_ptr(proj));

        model->wireframe = show_wireframe;
        if (model) {
            model->Draw(shader_program);
        }

        DrawCoordinateAxes();
    }
}

void SimpleObjViewer::DrawUI() {
    ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(350, 600), ImGuiCond_FirstUseEver);

    bool open = ImGui::Begin("JEM - Simple OBJ Viewer");

    if (open) {
        ImGui::TextWrapped("Model: %s", model_path.empty() ? "<none>" : model_path.c_str());

        ImGui::Separator();

        if (ImGui::CollapsingHeader("View Options", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::Checkbox("Show Axes", &show_axes);
            ImGui::Checkbox("Show Grid", &show_grid);
            ImGui::Checkbox("Wireframe", &show_wireframe);

            ImGui::Separator();

            if (ImGui::Button("Front")) camera->ToFront();
            ImGui::SameLine();
            if (ImGui::Button("Left")) camera->ToLeft();
            ImGui::SameLine();
            if (ImGui::Button("Top")) camera->ToTop();

            if (ImGui::Button("Reset Camera")) {
                camera->ResetCamera();
            }
        }

        if (ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::Checkbox("Orbit Mode", &camera->orbit_mode);
            ImGui::SliderFloat("Speed", &camera->speed, 0.1f, 20.0f);
            ImGui::SliderFloat("Sensitivity", &camera->sensitivity, 0.01f, 1.0f);
            ImGui::SliderFloat("FOV", &camera->fov, 10.0f, 90.0f);
            ImGui::SliderFloat("Distance", &camera->distance, 1.0f, 100.0f);
        }

        if (ImGui::CollapsingHeader("Ray Marching", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::Checkbox("Enable Ray Marching", &use_ray_marching);
            ImGui::SliderFloat("Max Distance##RM", &ray_marcher->max_distance, 10.0f, 200.0f);
            ImGui::SliderInt("Max Steps##RM", &ray_marcher->max_steps, 16, 256);
            ImGui::SliderFloat("Surface Distance##RM", &ray_marcher->surface_distance, 0.0001f, 0.1f, "%.4f");
            ImGui::SliderFloat("Step Size##RM", &ray_marcher->step_size, 0.1f, 2.0f);
            
            ImGui::Separator();
            const char* modes[] = {"Solid", "Normal", "Distance", "Steps"};
            ImGui::Combo("Render Mode##RM", &ray_marcher->render_mode, modes, 4);
        }

        if (model && ImGui::CollapsingHeader("Model Transform", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::DragFloat3("Position##Model", &model->transform.position[0], 0.01f);
            ImGui::DragFloat3("Rotation##Model", &model->transform.rotation[0], 1.0f);
            ImGui::DragFloat3("Scale##Model", &model->transform.scale[0], 0.01f, 0.01f, 10.0f);
            ImGui::ColorEdit3("Color##Model", &model->color[0]);
        }

        ImGui::Separator();
        ImGui::TextDisabled("Controls:");
        ImGui::TextDisabled("Left Mouse: Rotate");
        ImGui::TextDisabled("W/S: Zoom (orbit)");
        ImGui::TextDisabled("Scroll: Zoom");
    }

    ImGui::End();

    if (show_demo_window) {
        ImGui::ShowDemoWindow(&show_demo_window);
    }
}