#include "hw3.h"
#include "3rdparty/glad.h" // needs to be included before GLFW!
#include "3rdparty/glfw/include/GLFW/glfw3.h"
#include "3rdparty/glm-master/glm/glm.hpp"
#include "3rdparty/glm-master/glm/gtc/matrix_transform.hpp"
#include "3rdparty/glm-master/glm/gtc/type_ptr.hpp"
#include "3rdparty/stb_image.h"
#include "3rdparty/stb_image_write.h"
#include "flexception.h"
#include "hw3_scenes.h"

#include <cmath>
#include <iostream>

using namespace hw3;

namespace {

// ---------------------------------------------------------------- shaders

const char *TRIANGLE_VERTEX_SHADER = R"(#version 330 core
layout (location = 0) in vec3 position;
uniform float time;
uniform float aspect;
void main() {
    float c = cos(time), s = sin(time);
    vec2 p = mat2(c, s, -s, c) * position.xy;
    gl_Position = vec4(p.x / aspect, p.y, 0.0, 1.0);
}
)";

const char *TRIANGLE_FRAGMENT_SHADER = R"(#version 330 core
out vec4 frag_color;
void main() {
    frag_color = vec4(0.9, 0.6, 0.1, 1.0);
}
)";

const char *MESH_VERTEX_SHADER = R"(#version 330 core
layout (location = 0) in vec3 in_position;
layout (location = 1) in vec3 in_color;
layout (location = 2) in vec2 in_uv;
layout (location = 3) in vec3 in_normal;
uniform mat4 world_to_clip;
out vec3 position;
out vec3 color;
out vec2 uv;
out vec3 normal;
void main() {
    position = in_position;
    color = in_color;
    uv = in_uv;
    normal = in_normal;
    gl_Position = world_to_clip * vec4(in_position, 1.0);
}
)";

const char *MESH_FRAGMENT_SHADER = R"(#version 330 core
in vec3 position;
in vec3 color;
in vec2 uv;
in vec3 normal;
out vec4 frag_color;

const int UNLIT = 0;
const int DIRECTIONAL = 1;
const int POINT_AND_SPOT = 2;

uniform int light_mode;
uniform bool use_texture;
uniform sampler2D color_texture;
uniform vec3 view_position;
uniform vec3 sun_direction;   // from the surface towards the light
uniform vec3 point_position;
uniform vec3 spot_position;
uniform vec3 spot_direction;  // from the light into the scene

const float AMBIENT = 0.1;
const float SPECULAR = 0.5;

// Phong: a diffuse term plus a highlight around the mirror direction.
vec3 phong(vec3 base, vec3 n, vec3 to_light) {
    vec3 to_view = normalize(view_position - position);
    float diffuse = max(dot(n, to_light), 0.0);
    float highlight = pow(max(dot(to_view, reflect(-to_light, n)), 0.0), 32.0);
    return diffuse * base + SPECULAR * highlight * vec3(1.0);
}

float attenuation(vec3 light_position) {
    float d = length(light_position - position);
    return 1.0 / (1.0 + 0.00045 * d + 0.000075 * d * d);
}

void main() {
    vec3 base = use_texture ? texture(color_texture, uv).rgb : color;
    vec3 n = normalize(normal);
    vec3 result = base;
    if (light_mode == DIRECTIONAL) {
        result = AMBIENT * base + phong(base, n, sun_direction);
    } else if (light_mode == POINT_AND_SPOT) {
        vec3 to_point = normalize(point_position - position);
        vec3 to_spot = normalize(spot_position - position);
        // Full brightness inside 5 degrees, fading to zero at 9 degrees.
        float cone = smoothstep(cos(radians(9.0)), cos(radians(5.0)),
                                dot(-to_spot, spot_direction));
        result = AMBIENT * base
               + 0.6 * attenuation(point_position) * phong(base, n, to_point)
               + 0.9 * attenuation(spot_position) * cone * phong(base, n, to_spot);
    }
    // Same gamma correction that balboa applies when it writes an image.
    frag_color = vec4(pow(clamp(result, 0.0, 1.0), vec3(1.0 / 2.2)), 1.0);
}
)";

GLuint compile_shader(GLenum type, const char *source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char log[512];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        Error(std::string("Shader compilation failed: ") + log);
    }
    return shader;
}

GLuint link_program(const char *vertex_source, const char *fragment_source) {
    GLuint vertex_shader = compile_shader(GL_VERTEX_SHADER, vertex_source);
    GLuint fragment_shader = compile_shader(GL_FRAGMENT_SHADER, fragment_source);
    GLuint program = glCreateProgram();
    glAttachShader(program, vertex_shader);
    glAttachShader(program, fragment_shader);
    glLinkProgram(program);
    GLint success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        char log[512];
        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        Error(std::string("Shader linking failed: ") + log);
    }
    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);
    return program;
}

// ---------------------------------------------------------------- window

struct Options {
    std::string scene;
    std::string texture;       // -texture <image>: use it instead of vertex colors
    std::string light = "sun"; // -light sun | moving | point_spot (homework 3.4)
    std::string screenshot;    // -screenshot <png>: save one frame and exit
    float time = 0;            // -time <seconds>: the moment the screenshot shows
};

Options parse_options(const std::vector<std::string> &params) {
    Options options;
    for (size_t i = 0; i < params.size(); i++) {
        bool has_value = i + 1 < params.size();
        if (params[i] == "-texture" && has_value) {
            options.texture = params[++i];
        } else if (params[i] == "-light" && has_value) {
            options.light = params[++i];
        } else if (params[i] == "-screenshot" && has_value) {
            options.screenshot = params[++i];
        } else if (params[i] == "-time" && has_value) {
            options.time = std::stof(params[++i]);
        } else {
            options.scene = params[i];
        }
    }
    if (options.light != "sun" && options.light != "moving" && options.light != "point_spot") {
        Error("Unknown light \"" + options.light + "\". Use sun, moving or point_spot.");
    }
    return options;
}

// Owns the window and its OpenGL context.
class Window {
public:
    Window(int width, int height, const Options &options) : options(options) {
        if (!glfwInit()) {
            Error("Failed to initialize GLFW");
        }
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); // required on macOS
        glfwWindowHint(GLFW_SAMPLES, 4);
        glfwWindowHint(GLFW_VISIBLE, options.screenshot.empty() ? GL_TRUE : GL_FALSE);
        window = glfwCreateWindow(width, height, "Balboa", nullptr, nullptr);
        if (window == nullptr) {
            glfwTerminate();
            Error("Failed to create a window with OpenGL 3.3");
        }
        glfwMakeContextCurrent(window);
        if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
            glfwTerminate();
            Error("Failed to load the OpenGL functions");
        }
        glEnable(GL_MULTISAMPLE);
    }
    ~Window() { glfwTerminate(); }
    Window(const Window &) = delete;
    Window &operator=(const Window &) = delete;

    // Call draw(time, seconds_since_last_frame) until the window is closed.
    template <typename Draw>
    void run(Draw draw) {
        float last = (float)glfwGetTime();
        while (!glfwWindowShouldClose(window)) {
            float now = (float)glfwGetTime();
            int width, height;
            glfwGetFramebufferSize(window, &width, &height);
            glViewport(0, 0, width, height);
            if (!options.screenshot.empty()) {
                draw(options.time, 0.f);
                save_screenshot(width, height);
                return;
            }
            if (pressed(GLFW_KEY_ESCAPE)) {
                glfwSetWindowShouldClose(window, true);
            }
            draw(now, now - last);
            last = now;
            glfwSwapBuffers(window);
            glfwPollEvents();
        }
    }

    bool pressed(int key) const { return glfwGetKey(window, key) == GLFW_PRESS; }

    float aspect() const {
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        return height > 0 ? float(width) / height : 1.f;
    }

private:
    void save_screenshot(int width, int height) const {
        std::vector<unsigned char> pixels(size_t(width) * height * 3);
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadBuffer(GL_BACK);
        glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
        stbi_flip_vertically_on_write(1); // OpenGL's first row is the bottom one
        if (!stbi_write_png(options.screenshot.c_str(), width, height, 3, pixels.data(), width * 3)) {
            Error("Failed to write " + options.screenshot);
        }
    }

    Options options;
    GLFWwindow *window = nullptr;
};

void clear(const Vector3f &color) {
    glClearColor(std::pow(color.x, 1 / 2.2f), std::pow(color.y, 1 / 2.2f),
                 std::pow(color.z, 1 / 2.2f), 1.f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

// ---------------------------------------------------------------- meshes

glm::mat4 to_glm(const Matrix4x4f &m) {
    glm::mat4 out;
    for (int column = 0; column < 4; column++) {
        for (int row = 0; row < 4; row++) {
            out[column][row] = m(row, column);
        }
    }
    return out;
}

struct GpuVertex {
    glm::vec3 position{0.f};
    glm::vec3 color{0.8f};
    glm::vec2 uv{0.f};
    glm::vec3 normal{0.f};
};

// All meshes of a scene in world space, in one vertex and one index buffer.
class GpuScene {
public:
    explicit GpuScene(const Scene &scene) {
        std::vector<GpuVertex> vertices;
        std::vector<unsigned int> indices;
        for (const TriangleMesh &mesh : scene.meshes) {
            append(mesh, vertices, indices);
        }
        index_count = (GLsizei)indices.size();

        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vertex_buffer);
        glGenBuffers(1, &index_buffer);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(GpuVertex), vertices.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, index_buffer);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);
        set_attribute(0, 3, offsetof(GpuVertex, position));
        set_attribute(1, 3, offsetof(GpuVertex, color));
        set_attribute(2, 2, offsetof(GpuVertex, uv));
        set_attribute(3, 3, offsetof(GpuVertex, normal));
    }
    ~GpuScene() {
        glDeleteVertexArrays(1, &vao);
        glDeleteBuffers(1, &vertex_buffer);
        glDeleteBuffers(1, &index_buffer);
    }
    GpuScene(const GpuScene &) = delete;
    GpuScene &operator=(const GpuScene &) = delete;

    void draw() const {
        glBindVertexArray(vao);
        glDrawElements(GL_TRIANGLES, index_count, GL_UNSIGNED_INT, nullptr);
    }

private:
    static void append(const TriangleMesh &mesh, std::vector<GpuVertex> &vertices,
                       std::vector<unsigned int> &indices) {
        size_t first = vertices.size(), count = mesh.vertices.size();
        glm::mat4 model = to_glm(mesh.model_matrix);
        // Normals must stay perpendicular to the surface when the model is
        // stretched, so they use the inverse transpose of the model matrix.
        glm::mat3 normal_matrix = glm::transpose(glm::inverse(glm::mat3(model)));
        for (size_t i = 0; i < count; i++) {
            GpuVertex v;
            const Vector3f &p = mesh.vertices[i];
            v.position = glm::vec3(model * glm::vec4(p.x, p.y, p.z, 1.f));
            if (mesh.vertex_colors.size() == count) {
                const Vector3f &c = mesh.vertex_colors[i];
                v.color = glm::vec3(c.x, c.y, c.z);
            }
            if (mesh.uvs.size() == count) {
                // Image files start at the top row, texture coordinates at the bottom.
                v.uv = glm::vec2(mesh.uvs[i].x, 1 - mesh.uvs[i].y);
            }
            if (mesh.vertex_normals.size() == count) {
                const Vector3f &n = mesh.vertex_normals[i];
                v.normal = glm::normalize(normal_matrix * glm::vec3(n.x, n.y, n.z));
            }
            vertices.push_back(v);
        }
        for (const Vector3i &face : mesh.faces) {
            for (int k = 0; k < 3; k++) {
                indices.push_back((unsigned int)(first + face[k]));
            }
            if (mesh.vertex_normals.size() != count) {
                // No normals in the file: sum up the normals of the faces around each vertex.
                GpuVertex &a = vertices[first + face.x], &b = vertices[first + face.y], &c = vertices[first + face.z];
                glm::vec3 n = glm::cross(b.position - a.position, c.position - a.position);
                a.normal += n;
                b.normal += n;
                c.normal += n;
            }
        }
    }

    static void set_attribute(GLuint location, GLint size, size_t offset) {
        glVertexAttribPointer(location, size, GL_FLOAT, GL_FALSE, sizeof(GpuVertex), (void *)offset);
        glEnableVertexAttribArray(location);
    }

    GLuint vao = 0, vertex_buffer = 0, index_buffer = 0;
    GLsizei index_count = 0;
};

GLuint upload_texture(int width, int height, const unsigned char *data) {
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    // The image is gamma encoded: GL_SRGB8 lets the GPU convert it to linear color.
    glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);
    return texture;
}

GLuint load_texture(const std::string &filename) {
    if (filename.empty()) {
        // The shader always has a texture to look at, even when it is not used.
        const unsigned char white[3] = {255, 255, 255};
        return upload_texture(1, 1, white);
    }
    int width, height, channels;
    unsigned char *data = stbi_load(filename.c_str(), &width, &height, &channels, 3);
    if (data == nullptr) {
        Error("Failed to load texture " + filename);
    }
    GLuint texture = upload_texture(width, height, data);
    stbi_image_free(data);
    return texture;
}

// Homework 3.3 and 3.4 only differ in whether the lights are on.
void view_scene(const std::vector<std::string> &params, bool lit) {
    Options options = parse_options(params);
    if (options.scene.empty()) {
        std::cout << "Please pass a scene, for example ../scenes/hw3/bunny.json" << std::endl;
        return;
    }
    Scene scene = parse_scene(options.scene);
    Window window(scene.camera.resolution.x, scene.camera.resolution.y, options);
    GLuint program = link_program(MESH_VERTEX_SHADER, MESH_FRAGMENT_SHADER);
    GpuScene gpu_scene(scene);
    GLuint texture = load_texture(options.texture);

    // The columns of cam_to_world are the camera's right, up and backward
    // directions, followed by its position.
    glm::mat4 cam_to_world = to_glm(scene.camera.cam_to_world);
    glm::vec3 right(cam_to_world[0]), up(cam_to_world[1]), forward(-cam_to_world[2]);
    glm::vec3 start(cam_to_world[3]), position = start;

    glEnable(GL_DEPTH_TEST);
    glUseProgram(program);
    auto uniform = [&](const char *name) { return glGetUniformLocation(program, name); };
    auto set_vec3 = [&](const char *name, const glm::vec3 &v) {
        glUniform3fv(uniform(name), 1, glm::value_ptr(v));
    };
    glUniform1i(uniform("use_texture"), !options.texture.empty());
    glUniform1i(uniform("light_mode"), !lit ? 0 : options.light == "point_spot" ? 2 : 1);
    // One lamp to the upper right of the starting camera, one spotlight on it.
    float distance = glm::length(start);
    set_vec3("point_position", start + distance * (0.6f * right + 0.6f * up));
    set_vec3("spot_position", start);
    set_vec3("spot_direction", forward);

    window.run([&](float time, float elapsed) {
        float step = 2 * elapsed;
        if (window.pressed(GLFW_KEY_W)) position += step * forward;
        if (window.pressed(GLFW_KEY_S)) position -= step * forward;
        if (window.pressed(GLFW_KEY_A)) position -= step * right;
        if (window.pressed(GLFW_KEY_D)) position += step * right;

        glm::mat4 view = glm::lookAt(position, position + forward, up);
        glm::mat4 projection = glm::perspective(2 * std::atan((float)scene.camera.s), window.aspect(),
                                                (float)scene.camera.z_near, (float)scene.camera.z_far);
        glm::vec3 sun(1.f);
        if (options.light == "moving") {
            // Circle around the line of sight, a little in front of the model.
            sun = std::cos(time) * right + std::sin(time) * up - 0.5f * forward;
        }
        clear(scene.background);
        glUniformMatrix4fv(uniform("world_to_clip"), 1, GL_FALSE, glm::value_ptr(projection * view));
        set_vec3("view_position", position);
        set_vec3("sun_direction", glm::normalize(sun));
        gpu_scene.draw();
    });
    glDeleteTextures(1, &texture);
    glDeleteProgram(program);
}

const Vector3f PURPLE{0.6f, 0.3f, 0.9f};

} // namespace

void hw_3_1(const std::vector<std::string> &params) {
    // Homework 3.1: open a window
    Window window(800, 600, parse_options(params));
    window.run([](float, float) { clear(PURPLE); });
}

void hw_3_2(const std::vector<std::string> &params) {
    // Homework 3.2: a triangle that the vertex shader rotates over time
    Window window(800, 600, parse_options(params));
    GLuint program = link_program(TRIANGLE_VERTEX_SHADER, TRIANGLE_FRAGMENT_SHADER);
    const float vertices[] = {
        -0.5f, -0.5f, 0.0f,
         0.5f, -0.5f, 0.0f,
         0.0f,  0.5f, 0.0f,
    };
    GLuint vao, vertex_buffer;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vertex_buffer);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);

    glUseProgram(program);
    window.run([&](float time, float) {
        clear(PURPLE);
        glUniform1f(glGetUniformLocation(program, "time"), time);
        glUniform1f(glGetUniformLocation(program, "aspect"), window.aspect());
        glDrawArrays(GL_TRIANGLES, 0, 3);
    });
    glDeleteBuffers(1, &vertex_buffer);
    glDeleteVertexArrays(1, &vao);
    glDeleteProgram(program);
}

void hw_3_3(const std::vector<std::string> &params) {
    // Homework 3.3: render a scene with vertex colors or a texture, WASD to move
    view_scene(params, false);
}

void hw_3_4(const std::vector<std::string> &params) {
    // Homework 3.4: the same viewer with lighting
    view_scene(params, true);
}
