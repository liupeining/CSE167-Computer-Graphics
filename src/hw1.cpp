#include "hw1.h"
#include "hw1_scenes.h"

using namespace hw1;

Image3 hw_1_1(const std::vector<std::string>& params) {
	// Homework 1.1: render a circle at the specified
	// position, with the specified radius and color.

	Image3 img(640 /* width */, 480 /* height */);

	//default paramaters
	Vector2 center = Vector2{ img.width / 2 + Real(0.5), img.height / 2 + Real(0.5) };
	Real radius = 100.0;
	Vector3 color = Vector3{ 1.0, 0.5, 0.5 };

	//input paramaters
	for (int i = 0; i < (int)params.size(); i++) {
		if (params[i] == "-center") {
			Real x = std::stof(params[++i]);
			Real y = std::stof(params[++i]);
			center = Vector2{ x, y };
		}
		else if (params[i] == "-radius") {
			radius = std::stof(params[++i]);
		}
		else if (params[i] == "-color") {
			Real r = std::stof(params[++i]);
			Real g = std::stof(params[++i]);
			Real b = std::stof(params[++i]);
			color = Vector3{ r, g, b };
		}
	}

	for (int y = 0; y < img.height; y++) {
		for (int x = 0; x < img.width; x++) {
			if (pow(x + 0.5 - center.x, 2) + pow(y + 0.5 - center.y, 2) <= radius * radius)
				img(x, y) = Vector3{ color.x, color.y, color.z };
			else
				img(x, y) = Vector3{ 0.5, 0.5, 0.5 };
		}
	}
	return img;
}

Image3 hw_1_2(const std::vector<std::string>& params) {
	// Homework 1.2: render multiple circles
	if (params.size() == 0 || params.size() > 1) {
		return Image3(0, 0);
	}
	int scene_id = std::stoi(params[0]);
	const CircleScene& scene = hw1_2_scenes[scene_id];
	Image3 img(scene.resolution.x, scene.resolution.y);

	for (int y = 0; y < img.height; y++) {
		for (int x = 0; x < img.width; x++) {
			img(x, y) = Vector3{ 0.5, 0.5, 0.5 };
			for (int i = 0; i < scene.objects.size(); i++) {
				int leftBound = scene.objects[i].center.x - scene.objects[i].radius;
				int rightBound = scene.objects[i].center.x + scene.objects[i].radius;
				int topBound = scene.objects[i].center.y - scene.objects[i].radius;
				int bottomBound = scene.objects[i].center.y + scene.objects[i].radius;

				if (x >= leftBound && x <= rightBound && y >= topBound && y <= bottomBound) {
					if (pow(x + 0.5 - scene.objects[i].center.x, 2) + pow(y + 0.5 - scene.objects[i].center.y, 2) < pow(scene.objects[i].radius, 2))
						img(x, y) = Vector3{ scene.objects[i].color.x, scene.objects[i].color.y, scene.objects[i].color.z };
				}
			}
		}
	}
	return img;

	/*
	struct Circle {
		Vector2 center;
		Real radius;
		Vector3 color;
		Real alpha;
		Matrix3x3 transform;
	};

	struct CircleScene {
		Vector2i resolution;
		Vector3 background;
		std::vector<Circle> objects;
	};

	*/
}

Image3 hw_1_3(const std::vector<std::string>& params) {
	// Homework 1.3: render multiple shapes
	if (params.size() == 0) {
		return Image3(0, 0);
	}
	Scene scene = parse_scene(params[0]);
	//std::cout << scene << std::endl;

	Image3 img(scene.resolution.x, scene.resolution.y);

	for (int y = 0; y < img.height; y++) {
		for (int x = 0; x < img.width; x++) {
			img(x, y) = Vector3{ scene.background.x, scene.background.y, scene.background.z };
			for (int i = 0; i < scene.shapes.size(); i++) {
				if (auto* circle = std::get_if<Circle>(&scene.shapes[i])) {
					if (pow(x + 0.5 - circle->center.x, 2) + pow(y + 0.5 - circle->center.y, 2) <= pow(circle->radius, 2))
						img(x, y) = Vector3{ circle->color.x, circle->color.y, circle->color.z };
				}
				else if (auto* rectangle = std::get_if<Rectangle>(&scene.shapes[i])) {
					if (x + 0.5 >= rectangle->p_min.x && x + 0.5 <= rectangle->p_max.x && y + 0.5 >= rectangle->p_min.y && y + 0.5 <= rectangle->p_max.y) {
						img(x, y) = Vector3{ rectangle->color.x, rectangle->color.y, rectangle->color.z };
					}
				}
				else if (auto* triangle = std::get_if<Triangle>(&scene.shapes[i])) {
					auto sign = [](Vector2 p1, Vector2 p2, Vector2 p3) {
						return (p1.x - p3.x) * (p2.y - p3.y) - (p2.x - p3.x) * (p1.y - p3.y);
					};
					Vector2 pt{ x + 0.5, y + 0.5 };
					bool b1 = sign(pt, triangle->p0, triangle->p1) < 0.0f;
					bool b2 = sign(pt, triangle->p1, triangle->p2) < 0.0f;
					bool b3 = sign(pt, triangle->p2, triangle->p0) < 0.0f;
					if ((b1 == b2) && (b2 == b3))  img(x, y) = Vector3{ triangle->color.x, triangle->color.y, triangle->color.z };
				}
			}
		}
	}
	return img;
}

Image3 hw_1_4(const std::vector<std::string>& params) {
	// Homework 1.4: render transformed shapes
	if (params.size() == 0) {
		return Image3(0, 0);
	}

	Scene scene = parse_scene(params[0]);
	Image3 img(scene.resolution.x, scene.resolution.y);
	Vector3 trans_vec = Vector3(0, 0, 1);

	//hw1.4
	for (int y = 0; y < img.height; y++) {
		for (int x = 0; x < img.width; x++) {
			img(x, y) = Vector3{ scene.background.x, scene.background.y, scene.background.z };
			for (int i = 0; i < scene.shapes.size(); i++) {
				if (auto* circle = std::get_if<Circle>(&scene.shapes[i])) {
					trans_vec = inverse(circle->transform) * Vector3(x + 0.5, y + 0.5, 1.0);
					if (pow(trans_vec.x - circle->center.x, 2) + pow(trans_vec.y - circle->center.y, 2) <= pow(circle->radius, 2)) {
						img(x, y) = Vector3{ circle->color.x, circle->color.y, circle->color.z };
					}
				}
				else if (auto* rectangle = std::get_if<Rectangle>(&scene.shapes[i])) {
					trans_vec = inverse(rectangle->transform) * Vector3(x + 0.5, y + 0.5, 1.0);
					if (trans_vec.x >= rectangle->p_min.x && trans_vec.x <= rectangle->p_max.x && trans_vec.y >= rectangle->p_min.y && trans_vec.y <= rectangle->p_max.y) {
						img(x, y) = Vector3{ rectangle->color.x, rectangle->color.y, rectangle->color.z };
					}
				}
				else if (auto* triangle = std::get_if<Triangle>(&scene.shapes[i])) {
					trans_vec = inverse(triangle->transform) * Vector3(x + 0.5, y + 0.5, 1.0);
					auto sign = [](Vector2 p1, Vector2 p2, Vector2 p3) {
						return (p1.x - p3.x) * (p2.y - p3.y) - (p2.x - p3.x) * (p1.y - p3.y);
					};
					Vector2 pt{ trans_vec.x, trans_vec.y };
					bool b1 = sign(pt, triangle->p0, triangle->p1) < 0.0f;
					bool b2 = sign(pt, triangle->p1, triangle->p2) < 0.0f;
					bool b3 = sign(pt, triangle->p2, triangle->p0) < 0.0f;
					if ((b1 == b2) && (b2 == b3)) {
						img(x, y) = Vector3{ triangle->color.x, triangle->color.y, triangle->color.z };
					}
				}
			}
		}
	}
	return img;

	//bonus
	/*double step = 0.05;
	Matrix3x3 identity = Matrix3x3::identity();
	for (double t = 0; t <= 1; t += step) {
		for (int y = 0; y < img.height; y++) {
			for (int x = 0; x < img.width; x++) {
				img(x, y) = Vector3{ scene.background.x, scene.background.y, scene.background.z };
				for (int i = 0; i < scene.shapes.size(); i++) {
					if (auto* circle = std::get_if<Circle>(&scene.shapes[i])) {
						trans_vec = inverse(lerp(circle->transform, identity, t)) * Vector3(x + 0.5, y + 0.5, 1.0);
						if (pow(trans_vec.x - circle->center.x, 2) + pow(trans_vec.y - circle->center.y, 2) <= pow(circle->radius, 2)) {
							img(x, y) = Vector3{ circle->color.x, circle->color.y, circle->color.z };
						}
					}
					else if (auto* rectangle = std::get_if<Rectangle>(&scene.shapes[i])) {
						trans_vec = inverse(lerp(rectangle->transform, identity, t)) * Vector3(x + 0.5, y + 0.5, 1.0);
						if (trans_vec.x >= rectangle->p_min.x && trans_vec.x <= rectangle->p_max.x && trans_vec.y >= rectangle->p_min.y && trans_vec.y <= rectangle->p_max.y) {
							img(x, y) = Vector3{ rectangle->color.x, rectangle->color.y, rectangle->color.z };
						}
					}
					else if (auto* triangle = std::get_if<Triangle>(&scene.shapes[i])) {
						trans_vec = inverse(lerp(triangle->transform, identity, t)) * Vector3(x + 0.5, y + 0.5, 1.0);
						auto sign = [](Vector2 p1, Vector2 p2, Vector2 p3) {
							return (p1.x - p3.x) * (p2.y - p3.y) - (p2.x - p3.x) * (p1.y - p3.y);
						};
						Vector2 pt{ trans_vec.x, trans_vec.y };
						bool b1 = sign(pt, triangle->p0, triangle->p1) < 0.0f;
						bool b2 = sign(pt, triangle->p1, triangle->p2) < 0.0f;
						bool b3 = sign(pt, triangle->p2, triangle->p0) < 0.0f;
						if ((b1 == b2) && (b2 == b3)) {
							img(x, y) = Vector3{ triangle->color.x, triangle->color.y, triangle->color.z };
						}
					}
				}
			}
		}
		std::string filename = "hw_1_4_" + std::to_string(t) + ".png";
		imwrite(filename, img);
	}
	return img;*/
	// ./ffmpeg.exe -framerate 0.5 -i hw_1_4\(%d\).png -c:v libx264 -vf "fps=25,format=yuv420p" -pix_fmt yuv420p output.mp4
}

Image3 hw_1_5(const std::vector<std::string>& params) {
	// Homework 1.5: antialiasing
	if (params.size() == 0) {
		return Image3(0, 0);
	}

	Scene scene = parse_scene(params[0]);
	//std::cout << scene << std::endl;
	Image3 img(scene.resolution.x, scene.resolution.y);
	Vector3 trans_vec = Vector3(0, 0, 1);

	for (int y = 0; y < img.height; y++) {
		for (int x = 0; x < img.width; x++) {
			Vector3 img_color = Vector3(0.0, 0.0, 0.0);
			for (int sub_x = 0; sub_x < 4; sub_x++) {
				for (int sub_y = 0; sub_y < 4; sub_y++) {
					Vector3 sub_color = Vector3{ scene.background.x, scene.background.y, scene.background.z };
					for (int i = 0; i < scene.shapes.size(); i++) {
						if (auto* circle = std::get_if<Circle>(&scene.shapes[i])) {
							trans_vec = inverse(circle->transform) * Vector3(x + 0.125 + sub_x * 0.25, y + 0.125 + sub_y * 0.25, 1.0);
							if (pow(trans_vec.x - circle->center.x, 2) + pow(trans_vec.y - circle->center.y, 2) <= pow(circle->radius, 2)) {
								sub_color = Vector3{ circle->color.x, circle->color.y, circle->color.z };
							}
						}
						else if (auto* rectangle = std::get_if<Rectangle>(&scene.shapes[i])) {
							trans_vec = inverse(rectangle->transform) * Vector3(x + 0.125 + sub_x * 0.25, y + 0.125 + sub_y * 0.25, 1.0);
							if (trans_vec.x >= rectangle->p_min.x && trans_vec.x <= rectangle->p_max.x && trans_vec.y >= rectangle->p_min.y && trans_vec.y <= rectangle->p_max.y) {
								sub_color = Vector3{ rectangle->color.x, rectangle->color.y, rectangle->color.z };
							}
						}
						else if (auto* triangle = std::get_if<Triangle>(&scene.shapes[i])) {
							trans_vec = inverse(triangle->transform) * Vector3(x + 0.125 + sub_x * 0.25, y + 0.125 + sub_y * 0.25, 1.0);
							auto sign = [](Vector2 p1, Vector2 p2, Vector2 p3) {
								return (p1.x - p3.x) * (p2.y - p3.y) - (p2.x - p3.x) * (p1.y - p3.y);
							};
							Vector2 pt{ trans_vec.x, trans_vec.y };
							bool b1 = sign(pt, triangle->p0, triangle->p1) < 0.0f;
							bool b2 = sign(pt, triangle->p1, triangle->p2) < 0.0f;
							bool b3 = sign(pt, triangle->p2, triangle->p0) < 0.0f;
							if ((b1 == b2) && (b2 == b3)) {
								sub_color = Vector3{ triangle->color.x, triangle->color.y, triangle->color.z };
							}
						}
					}
					img_color = img_color + sub_color;
				}
			}
			img(x, y) = Vector3(img_color.x / 16.0, img_color.y / 16.0, img_color.z / 16.0);
		}
	}
	return img;
}

Image3 hw_1_6(const std::vector<std::string>& params) {
	// Homework 1.6: alpha blending
	if (params.size() == 0) {
		return Image3(0, 0);
	}

	Scene scene = parse_scene(params[0]);
	Image3 img(scene.resolution.x, scene.resolution.y);
	Vector3 trans_vec = Vector3(0, 0, 1);

	//combine anti-aliasing with alpha blending
	for (int y = 0; y < img.height; y++) {
		for (int x = 0; x < img.width; x++) {
			Vector3 img_color = Vector3(0.0, 0.0, 0.0);
			for (int sub_x = 0; sub_x < 4; sub_x++) {
				for (int sub_y = 0; sub_y < 4; sub_y++) {
					Vector3 now_color = Vector3{ scene.background.x, scene.background.y, scene.background.z };
					for (int i = 0; i < scene.shapes.size(); i++) {
						Vector3 shape_color = Vector3(0, 0, 0);
						double shape_alpha = 0.0;
						if (auto* circle = std::get_if<Circle>(&scene.shapes[i])) {
							trans_vec = inverse(circle->transform) * Vector3(x + 0.125 + sub_x * 0.25, y + 0.125 + sub_y * 0.25, 1.0);
							if (pow(trans_vec.x - circle->center.x, 2) + pow(trans_vec.y - circle->center.y, 2) <= pow(circle->radius, 2)) {
								shape_color = Vector3{ circle->color.x, circle->color.y, circle->color.z };
								shape_alpha = circle->alpha;
							}
						}
						else if (auto* rectangle = std::get_if<Rectangle>(&scene.shapes[i])) {
							trans_vec = inverse(rectangle->transform) * Vector3(x + 0.125 + sub_x * 0.25, y + 0.125 + sub_y * 0.25, 1.0);
							if (trans_vec.x >= rectangle->p_min.x && trans_vec.x <= rectangle->p_max.x && trans_vec.y >= rectangle->p_min.y && trans_vec.y <= rectangle->p_max.y) {
								shape_color = Vector3{ rectangle->color.x, rectangle->color.y, rectangle->color.z };
								shape_alpha = rectangle->alpha;
							}
						}
						else if (auto* triangle = std::get_if<Triangle>(&scene.shapes[i])) {
							trans_vec = inverse(triangle->transform) * Vector3(x + 0.125 + sub_x * 0.25, y + 0.125 + sub_y * 0.25, 1.0);
							auto sign = [](Vector2 p1, Vector2 p2, Vector2 p3) {
								return (p1.x - p3.x) * (p2.y - p3.y) - (p2.x - p3.x) * (p1.y - p3.y);
							};
							Vector2 pt{ trans_vec.x, trans_vec.y };
							bool b1 = sign(pt, triangle->p0, triangle->p1) < 0.0f;
							bool b2 = sign(pt, triangle->p1, triangle->p2) < 0.0f;
							bool b3 = sign(pt, triangle->p2, triangle->p0) < 0.0f;
							if ((b1 == b2) && (b2 == b3)) {
								shape_color = Vector3{ triangle->color.x, triangle->color.y, triangle->color.z };
								shape_alpha = triangle->alpha;
							}
						}
						now_color = shape_color * shape_alpha + now_color * (1.0 - shape_alpha);
					}
					img_color = img_color + now_color;
				}
			}
			img(x, y) = Vector3(img_color.x / 16.0, img_color.y / 16.0, img_color.z / 16.0);
		}
	}
	return img;
}
