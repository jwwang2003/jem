#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <memory>
#include <vector>
#include <string>

// Forward declarations
struct GLFWwindow;
class ImDrawData;

/**
 * @brief Simple transform component for model positioning
 */
struct Transform {
    glm::vec3 position{0.0f};
    glm::vec3 rotation{0.0f};  // Euler angles in degrees
    glm::vec3 scale{1.0f};

    glm::mat4 GetMatrix() const {
        glm::mat4 mat(1.0f);
        mat = glm::translate(mat, position);
        mat = glm::rotate(mat, glm::radians(rotation.x), glm::vec3(1, 0, 0));
        mat = glm::rotate(mat, glm::radians(rotation.y), glm::vec3(0, 1, 0));
        mat = glm::rotate(mat, glm::radians(rotation.z), glm::vec3(0, 0, 1));
        mat = glm::scale(mat, scale);
        return mat;
    }
};

/**
 * @brief Simple camera implementation with FPS and orbit controls
 */
class SimpleCamera {
  public:
    glm::vec3 position{0.0f, 0.0f, 3.0f};
    glm::vec3 target{0.0f, 0.0f, 0.0f};
    glm::vec3 up{0.0f, 1.0f, 0.0f};

    float yaw{-90.0f};
    float pitch{0.0f};
    float distance{20.0f};

    float fov{45.0f};
    float speed{5.0f};
    float sensitivity{0.1f};

    bool orbit_mode{true};
    bool first_mouse{true};
    float last_x{0.0f}, last_y{0.0f};

  public:
    SimpleCamera() = default;

    glm::mat4 GetViewMatrix() const {
        if (orbit_mode) {
            glm::vec3 cam_pos = target;
            cam_pos += distance * glm::vec3(cos(glm::radians(yaw)) * cos(glm::radians(pitch)),
                                            sin(glm::radians(pitch)),
                                            sin(glm::radians(yaw)) * cos(glm::radians(pitch)));
            return glm::lookAt(cam_pos, target, up);
        } else {
            glm::vec3 front;
            front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
            front.y = sin(glm::radians(pitch));
            front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
            return glm::lookAt(position, position + front, up);
        }
    }

    void ResetCamera() {
        position = glm::vec3(0.0f, 0.0f, 3.0f);
        target = glm::vec3(0.0f);
        yaw = -90.0f;
        pitch = 0.0f;
        distance = 20.0f;
    }

    void ToFront() {
        yaw = 0.0f;
        pitch = 0.0f;
        distance = 20.0f;
    }

    void ToLeft() {
        yaw = 90.0f;
        pitch = 0.0f;
        distance = 20.0f;
    }

    void ToTop() {
        yaw = 0.0f;
        pitch = 89.0f;
        distance = 20.0f;
    }
};

/**
 * @brief Simple renderer for OBJ files with OpenGL
 */
class SimpleModel {
  public:
    std::string name;
    std::string file_path;

    Transform transform;
    bool visible{true};
    bool wireframe{false};

    unsigned int vao{0}, vbo{0}, ebo{0};
    unsigned int index_count{0};
    glm::vec3 color{0.8f, 0.8f, 0.9f};

  public:
    SimpleModel();
    ~SimpleModel();

    bool LoadOBJ(const std::string& path);
    void UpdateGPU();
    void Draw(unsigned int shader_program);
    void GetBounds(glm::vec3& out_center, float& out_radius) const;

  private:
    std::vector<glm::vec3> vertices;
    std::vector<glm::vec3> normals;
    std::vector<unsigned int> indices;

    void SetupMesh();
    void ClearGPU();
};

/**
 * @brief Ray marching renderer for distance field visualization
 */
class RayMarchRenderer {
  public:
    unsigned int vao{0}, vbo{0};
    unsigned int shader_program{0};

    // Ray marching parameters
    float max_distance{50.0f};
    int max_steps{128};
    float surface_distance{0.001f};
    float step_size{1.0f};
    int render_mode{0};  // 0=solid, 1=normal, 2=distance, 3=steps

    RayMarchRenderer() = default;
    ~RayMarchRenderer();

    void Init();
    void Render(const glm::mat4& view, const glm::mat4& proj, const glm::vec3& model_center, float model_radius);

  private:
    void SetupShaders();
    void SetupQuad();
};

/**
 * @brief Main OBJ viewer application
 */
class SimpleObjViewer {
  public:
    std::shared_ptr<SimpleCamera> camera;
    std::shared_ptr<SimpleModel> model;
    std::shared_ptr<RayMarchRenderer> ray_marcher;

    bool show_wireframe{false};
    bool show_axes{true};
    bool show_grid{false};
    bool show_demo_window{false};
    bool use_ray_marching{false};

    std::string model_path;
    unsigned int shader_program{0};

  public:
    SimpleObjViewer();
    ~SimpleObjViewer() = default;

    void Init(int width = 1280, int height = 720);
    bool LoadModel(const std::string& path);
    void Update(GLFWwindow* window, float delta_time);
    void Draw(unsigned int shader_program);
    void DrawUI();

  private:
    int window_width{1280};
    int window_height{720};
    unsigned int axes_vao{0};
    glm::vec3 model_center{0.0f};
    float model_radius{1.0f};

    void SetupShaders();
    void DrawCoordinateAxes();
    void UpdateInput(GLFWwindow* window, float delta_time);
    void CalculateModelBounds();
};
