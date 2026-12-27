#include "hw2.h"
#include "hw2_scenes.h"

#include <algorithm>
#include <cmath>

using namespace hw2;

namespace {

const int GRID = 4; // 4x4 samples per pixel

struct Vertex {
    Vector3 position; // camera space: the camera is at the origin, looking at -z
    Vector3 color;
};

struct ScreenVertex {
    Vector2 position;   // in pixels, y pointing down
    Real inverse_depth; // 1 / distance in front of the camera
    Vector3 color;
};

// Draws camera-space triangles into a color buffer and a depth buffer that
// both store GRID x GRID samples per pixel.
class Rasterizer {
public:
    Rasterizer(int width, int height, Real s, Real z_near, const Vector3 &background)
        : width(width), height(height), s(s), z_near(z_near),
          colors(size_t(width) * height * GRID * GRID, background),
          inverse_depths(colors.size(), Real(0)) {}

    // Cut off the part of the triangle in front of the near plane (bonus of
    // homework 2.1), then draw the one or two triangles that remain.
    void draw(const Vertex &v0, const Vertex &v1, const Vertex &v2) {
        const Vertex in[3] = {v0, v1, v2};
        std::vector<ScreenVertex> polygon;
        for (int i = 0; i < 3; i++) {
            const Vertex &a = in[i], &b = in[(i + 1) % 3];
            Real da = -a.position.z - z_near, db = -b.position.z - z_near;
            if (da >= 0) {
                polygon.push_back(project(a));
            }
            if ((da >= 0) != (db >= 0)) {
                Real t = da / (da - db);
                Vertex cut{a.position + (b.position - a.position) * t,
                           a.color + (b.color - a.color) * t};
                cut.position.z = -z_near;
                polygon.push_back(project(cut));
            }
        }
        for (size_t i = 2; i < polygon.size(); i++) {
            fill(polygon[0], polygon[i - 1], polygon[i]);
        }
    }

    Image3 resolve() const {
        Image3 img(width, height);
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                Vector3 sum{0, 0, 0};
                for (int sy = 0; sy < GRID; sy++) {
                    for (int sx = 0; sx < GRID; sx++) {
                        sum += colors[index(x * GRID + sx, y * GRID + sy)];
                    }
                }
                img(x, y) = sum / Real(GRID * GRID);
            }
        }
        return img;
    }

private:
    size_t index(int sx, int sy) const { return size_t(sy) * width * GRID + sx; }

    ScreenVertex project(const Vertex &v) const {
        Real a = Real(width) / height;
        Real inverse_depth = -1 / v.position.z;
        Real x = v.position.x * inverse_depth;
        Real y = v.position.y * inverse_depth;
        return {Vector2{width * (x + s * a) / (2 * s * a), height * (s - y) / (2 * s)},
                inverse_depth, v.color};
    }

    void fill(const ScreenVertex &v0, const ScreenVertex &v1, const ScreenVertex &v2) {
        const Vector2 &a = v0.position, &b = v1.position, &c = v2.position;
        Real area = (b.y - c.y) * (a.x - c.x) + (c.x - b.x) * (a.y - c.y);
        if (area == 0) {
            return;
        }
        // Samples whose center can lie inside the triangle's bounding box.
        auto first = [](Real lo, int size) {
            return (int)std::ceil(std::clamp(lo * GRID - Real(0.5), Real(0), Real(size * GRID)));
        };
        auto last = [](Real hi, int size) {
            return (int)std::floor(std::clamp(hi * GRID - Real(0.5), Real(-1), Real(size * GRID - 1)));
        };
        int x0 = first(std::min({a.x, b.x, c.x}), width), x1 = last(std::max({a.x, b.x, c.x}), width);
        int y0 = first(std::min({a.y, b.y, c.y}), height), y1 = last(std::max({a.y, b.y, c.y}), height);

        for (int sy = y0; sy <= y1; sy++) {
            for (int sx = x0; sx <= x1; sx++) {
                Vector2 p{(sx + Real(0.5)) / GRID, (sy + Real(0.5)) / GRID};
                Real b0 = ((b.y - c.y) * (p.x - c.x) + (c.x - b.x) * (p.y - c.y)) / area;
                Real b1 = ((c.y - a.y) * (p.x - c.x) + (a.x - c.x) * (p.y - c.y)) / area;
                Real b2 = 1 - b0 - b1;
                if (b0 < 0 || b1 < 0 || b2 < 0) {
                    continue;
                }
                // 1/depth is linear on the screen; depth and color are not.
                // So weight each corner by its 1/depth, then normalize.
                Real w0 = b0 * v0.inverse_depth;
                Real w1 = b1 * v1.inverse_depth;
                Real w2 = b2 * v2.inverse_depth;
                Real inverse_depth = w0 + w1 + w2;
                size_t i = index(sx, sy);
                if (inverse_depth > inverse_depths[i]) {
                    inverse_depths[i] = inverse_depth;
                    colors[i] = (w0 * v0.color + w1 * v1.color + w2 * v2.color) / inverse_depth;
                }
            }
        }
    }

    int width, height;
    Real s, z_near;
    std::vector<Vector3> colors;
    std::vector<Real> inverse_depths; // 0 means nothing drawn: infinitely far
};

struct Options {
    Real s = 1;         // scaling factor of the view frustum
    Real z_near = 1e-6; // distance of the near clipping plane
    int scene_id = 0;
};

Options parse_options(const std::vector<std::string> &params) {
    Options options;
    for (int i = 0; i + 1 < (int)params.size(); i++) {
        if (params[i] == "-s") {
            options.s = std::stof(params[++i]);
        } else if (params[i] == "-znear") {
            options.z_near = std::stof(params[++i]);
        } else if (params[i] == "-scene_id") {
            options.scene_id = std::stoi(params[++i]);
        }
    }
    return options;
}

Image3 render_mesh(const std::vector<std::string> &params, bool use_vertex_colors) {
    Options options = parse_options(params);
    const TriangleMesh &mesh = meshes[options.scene_id];
    Rasterizer rasterizer(640, 480, options.s, options.z_near, Vector3{0.5, 0.5, 0.5});
    for (size_t f = 0; f < mesh.faces.size(); f++) {
        Vertex v[3];
        for (int k = 0; k < 3; k++) {
            int id = mesh.faces[f][k];
            v[k] = {mesh.vertices[id],
                    use_vertex_colors ? mesh.vertex_colors[id] : mesh.face_colors[f]};
        }
        rasterizer.draw(v[0], v[1], v[2]);
    }
    return rasterizer.resolve();
}

} // namespace

Image3 hw_2_1(const std::vector<std::string> &params) {
    // Homework 2.1: render a single 3D triangle
    Vector3 p[3] = {{0, 0, -1}, {1, 0, -1}, {0, 1, -1}};
    Vector3 color{1.0, 0.5, 0.5};
    auto read_vector = [&](int &i) {
        Real x = std::stof(params[++i]);
        Real y = std::stof(params[++i]);
        Real z = std::stof(params[++i]);
        return Vector3{x, y, z};
    };
    for (int i = 0; i < (int)params.size(); i++) {
        if (params[i] == "-p0") {
            p[0] = read_vector(i);
        } else if (params[i] == "-p1") {
            p[1] = read_vector(i);
        } else if (params[i] == "-p2") {
            p[2] = read_vector(i);
        } else if (params[i] == "-color") {
            color = read_vector(i);
        }
    }
    Options options = parse_options(params);
    Rasterizer rasterizer(640, 480, options.s, options.z_near, Vector3{0.5, 0.5, 0.5});
    rasterizer.draw({p[0], color}, {p[1], color}, {p[2], color});
    return rasterizer.resolve();
}

Image3 hw_2_2(const std::vector<std::string> &params) {
    // Homework 2.2: render a triangle mesh with one color per face
    return render_mesh(params, false);
}

Image3 hw_2_3(const std::vector<std::string> &params) {
    // Homework 2.3: render a triangle mesh with vertex colors
    return render_mesh(params, true);
}

Image3 hw_2_4(const std::vector<std::string> &params) {
    // Homework 2.4: render a scene with transformation
    if (params.size() == 0) {
        return Image3(0, 0);
    }
    Scene scene = parse_scene(params[0]);
    const Camera &camera = scene.camera;
    Rasterizer rasterizer(camera.resolution.x, camera.resolution.y,
                          camera.s, camera.z_near, scene.background);
    Matrix4x4 world_to_cam = inverse(camera.cam_to_world);
    for (const TriangleMesh &mesh : scene.meshes) {
        Matrix4x4 object_to_cam = world_to_cam * mesh.model_matrix;
        std::vector<Vertex> vertices;
        for (size_t i = 0; i < mesh.vertices.size(); i++) {
            const Vector3 &p = mesh.vertices[i];
            Vector4 q = object_to_cam * Vector4(p.x, p.y, p.z, Real(1));
            vertices.push_back({Vector3{q.x, q.y, q.z}, mesh.vertex_colors[i]});
        }
        for (const Vector3i &face : mesh.faces) {
            rasterizer.draw(vertices[face.x], vertices[face.y], vertices[face.z]);
        }
    }
    return rasterizer.resolve();
}
