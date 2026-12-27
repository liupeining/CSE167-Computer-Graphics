#include "hw1.h"
#include "hw1_scenes.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace hw1;

namespace {

// A shape together with the inverse of its transform, so that the 3x3
// inverse is computed once per shape instead of once per sample.
struct PreparedShape {
    const Shape *shape;
    Matrix3x3 screen_to_object;
};

std::vector<PreparedShape> prepare(const Scene &scene) {
    std::vector<PreparedShape> prepared;
    for (const Shape &shape : scene.shapes) {
        prepared.push_back({&shape, inverse(get_transform(shape))});
    }
    return prepared;
}

bool covers(const Circle &c, const Vector2 &p) {
    Vector2 d = p - c.center;
    return d.x * d.x + d.y * d.y <= c.radius * c.radius;
}

bool covers(const Rectangle &r, const Vector2 &p) {
    return p.x >= r.p_min.x && p.x <= r.p_max.x &&
           p.y >= r.p_min.y && p.y <= r.p_max.y;
}

// Which side of the edge a->b the point is on. A point is inside the
// triangle when it is on the same side of all three edges.
bool left_of(const Vector2 &p, const Vector2 &a, const Vector2 &b) {
    return (p.x - b.x) * (a.y - b.y) - (a.x - b.x) * (p.y - b.y) < 0;
}

bool covers(const Triangle &t, const Vector2 &p) {
    bool s0 = left_of(p, t.p0, t.p1);
    bool s1 = left_of(p, t.p1, t.p2);
    bool s2 = left_of(p, t.p2, t.p0);
    return s0 == s1 && s1 == s2;
}

// Color of one point on the screen. Shapes are listed back to front, so
// each one is blended over what is already there.
Vector3 sample_scene(const Scene &scene, const std::vector<PreparedShape> &shapes,
                     const Vector2 &screen_pos, bool use_alpha) {
    Vector3 color = scene.background;
    for (const PreparedShape &prepared : shapes) {
        // Move the sample into object space instead of moving the shape.
        Vector3 q = prepared.screen_to_object * Vector3(screen_pos.x, screen_pos.y, Real(1));
        std::visit([&](const auto &shape) {
            if (covers(shape, Vector2{q.x, q.y})) {
                Real alpha = use_alpha ? shape.alpha : Real(1);
                color = shape.color * alpha + color * (1 - alpha);
            }
        }, *prepared.shape);
    }
    return color;
}

// Average grid x grid evenly spaced samples in every pixel.
Image3 render(const Scene &scene, int grid, bool use_alpha) {
    Image3 img(scene.resolution.x, scene.resolution.y);
    std::vector<PreparedShape> shapes = prepare(scene);
    for (int y = 0; y < img.height; y++) {
        for (int x = 0; x < img.width; x++) {
            Vector3 sum{0, 0, 0};
            for (int sy = 0; sy < grid; sy++) {
                for (int sx = 0; sx < grid; sx++) {
                    Vector2 pos{x + (sx + Real(0.5)) / grid, y + (sy + Real(0.5)) / grid};
                    sum += sample_scene(scene, shapes, pos, use_alpha);
                }
            }
            img(x, y) = sum / Real(grid * grid);
        }
    }
    return img;
}

} // namespace

Image3 hw_1_1(const std::vector<std::string> &params) {
    // Homework 1.1: render a circle at the specified
    // position, with the specified radius and color.
    Image3 img(640 /* width */, 480 /* height */);

    Circle circle;
    circle.center = Vector2{img.width / 2 + Real(0.5), img.height / 2 + Real(0.5)};
    circle.radius = 100;
    circle.color = Vector3{1.0, 0.5, 0.5};
    for (int i = 0; i < (int)params.size(); i++) {
        if (params[i] == "-center") {
            Real x = std::stof(params[++i]);
            Real y = std::stof(params[++i]);
            circle.center = Vector2{x, y};
        } else if (params[i] == "-radius") {
            circle.radius = std::stof(params[++i]);
        } else if (params[i] == "-color") {
            Real r = std::stof(params[++i]);
            Real g = std::stof(params[++i]);
            Real b = std::stof(params[++i]);
            circle.color = Vector3{r, g, b};
        }
    }

    for (int y = 0; y < img.height; y++) {
        for (int x = 0; x < img.width; x++) {
            bool inside = covers(circle, Vector2{x + Real(0.5), y + Real(0.5)});
            img(x, y) = inside ? circle.color : Vector3{0.5, 0.5, 0.5};
        }
    }
    return img;
}

Image3 hw_1_2(const std::vector<std::string> &params) {
    // Homework 1.2: render multiple circles
    if (params.size() != 1) {
        return Image3(0, 0);
    }
    const CircleScene &scene = hw1_2_scenes[std::stoi(params[0])];
    Image3 img(scene.resolution.x, scene.resolution.y);
    std::fill(img.data.begin(), img.data.end(), scene.background);

    // Bonus: only visit the pixels inside each circle's bounding box.
    for (const Circle &circle : scene.objects) {
        int x0 = std::max(0, (int)std::floor(circle.center.x - circle.radius));
        int x1 = std::min(img.width - 1, (int)std::ceil(circle.center.x + circle.radius));
        int y0 = std::max(0, (int)std::floor(circle.center.y - circle.radius));
        int y1 = std::min(img.height - 1, (int)std::ceil(circle.center.y + circle.radius));
        for (int y = y0; y <= y1; y++) {
            for (int x = x0; x <= x1; x++) {
                if (covers(circle, Vector2{x + Real(0.5), y + Real(0.5)})) {
                    img(x, y) = circle.color;
                }
            }
        }
    }
    return img;
}

Image3 hw_1_3(const std::vector<std::string> &params) {
    // Homework 1.3: render multiple shapes
    if (params.size() == 0) {
        return Image3(0, 0);
    }
    Scene scene = parse_scene(params[0]);
    for (Shape &shape : scene.shapes) {
        set_transform(shape, Matrix3x3::identity());
    }
    return render(scene, 1, false);
}

Image3 hw_1_4(const std::vector<std::string> &params) {
    // Homework 1.4: render transformed shapes
    // Bonus: "-animate <frames>" also writes hw_1_4_000.png, hw_1_4_001.png, ...
    // moving every shape from its transform back to the identity.
    if (params.size() == 0) {
        return Image3(0, 0);
    }
    Scene scene = parse_scene(params[0]);
    int frames = 0;
    for (int i = 1; i + 1 < (int)params.size(); i++) {
        if (params[i] == "-animate") {
            frames = std::stoi(params[++i]);
        }
    }
    for (int f = 0; f < frames; f++) {
        Real t = frames > 1 ? f / Real(frames - 1) : Real(0);
        Scene moved = scene;
        for (Shape &shape : moved.shapes) {
            set_transform(shape, lerp(get_transform(shape), Matrix3x3::identity(), t));
        }
        char name[32];
        std::snprintf(name, sizeof(name), "hw_1_4_%03d.png", f);
        imwrite(name, render(moved, 4, false));
    }
    return render(scene, 1, false);
}

Image3 hw_1_5(const std::vector<std::string> &params) {
    // Homework 1.5: antialiasing with 4x4 samples per pixel
    if (params.size() == 0) {
        return Image3(0, 0);
    }
    return render(parse_scene(params[0]), 4, false);
}

Image3 hw_1_6(const std::vector<std::string> &params) {
    // Homework 1.6: alpha blending, combined with antialiasing
    if (params.size() == 0) {
        return Image3(0, 0);
    }
    return render(parse_scene(params[0]), 4, true);
}
