#include "hw2.h"
#include "hw2_scenes.h"

using namespace hw2;


Image3 hw_2_1(const std::vector<std::string>& params) {
	// Homework 2.1: render a single 3D triangle
	Image3 img(640 /* width */, 480 /* height */);
	Vector3 p0{ 0, 0, -1 };
	Vector3 p1{ 1, 0, -1 };
	Vector3 p2{ 0, 1, -1 };
	Real s = 1; // scaling factor of the view frustrum
	Vector3 color = Vector3{ 1.0, 0.5, 0.5 };
	Real z_near = 1e-6; // distance of the near clipping plane
	for (int i = 0; i < (int)params.size(); i++) {
		if (params[i] == "-s") {
			s = std::stof(params[++i]);
		}
		else if (params[i] == "-p0") {
			p0.x = std::stof(params[++i]);
			p0.y = std::stof(params[++i]);
			p0.z = std::stof(params[++i]);
		}
		else if (params[i] == "-p1") {
			p1.x = std::stof(params[++i]);
			p1.y = std::stof(params[++i]);
			p1.z = std::stof(params[++i]);
		}
		else if (params[i] == "-p2") {
			p2.x = std::stof(params[++i]);
			p2.y = std::stof(params[++i]);
			p2.z = std::stof(params[++i]);
		}
		else if (params[i] == "-color") {
			Real r = std::stof(params[++i]);
			Real g = std::stof(params[++i]);
			Real b = std::stof(params[++i]);
			color = Vector3{ r, g, b };
		}
		else if (params[i] == "-znear") {
			z_near = std::stof(params[++i]);
		}
	}

	//q1 normal part
	if (-p0.z < z_near || -p1.z < z_near || -p2.z < z_near) {
		for (int y = 0; y < img.height; y++) {
			for (int x = 0; x < img.width; x++) {
				img(x, y) = Vector3{ 0.5, 0.5, 0.5 };
			}
		}
		return img;
	}
	// Calculate aspect ratio
	float a = static_cast<float>(img.width) / static_cast<float>(img.height);

	//Perspective Projection with additional transformations
	auto project = [&img, s, a](const Vector3& p) -> Vector2 {
		float x_p = -p.x / p.z;
		float y_p = -p.y / p.z;

		float x_pp = img.width * (x_p + s * a) / (2 * s * a);
		float y_pp = img.height * (-y_p + s) / (2 * s);

		return { x_pp, y_pp };
	};

	Vector2 n_p0 = project(p0);
	Vector2 n_p1 = project(p1);
	Vector2 n_p2 = project(p2);


	for (int y = 0; y < img.height; y++) {
		for (int x = 0; x < img.width; x++) {
			Vector3 img_color = Vector3(0.0, 0.0, 0.0);
			for (int sub_x = 0; sub_x < 4; sub_x++) {
				for (int sub_y = 0; sub_y < 4; sub_y++) {
					Vector3 sub_color = Vector3(0.5, 0.5, 0.5);
					Vector2 p{ x + 0.125 + sub_x * 0.25, y + 0.125 + sub_y * 0.25 };
					auto sign = [](Vector2 p1, Vector2 p2, Vector2 p3) {
						return (p1.x - p3.x) * (p2.y - p3.y) - (p2.x - p3.x) * (p1.y - p3.y);
					};
					bool b1 = sign(p, n_p0, n_p1) < 0.0f;
					bool b2 = sign(p, n_p1, n_p2) < 0.0f;
					bool b3 = sign(p, n_p2, n_p0) < 0.0f;
					if ((b1 == b2) && (b2 == b3)) {
						sub_color = Vector3{ color.x, color.y, color.z };
					}
					img_color = img_color + sub_color;
				}
			}

			img(x, y) = Vector3(img_color.x / 16.0, img_color.y / 16.0, img_color.z / 16.0);
		}
	}
	return img;

	//-------------------bonus--------------------------
	//std::vector<Vector3> clippedVertices;
	//std::vector<Vector3> vertices = { p0, p1, p2 };
	//for (int i = 0; i < 3; i++) {
	//	Vector3 currentVertex = vertices[i];
	//	Vector3 nextVertex = vertices[(i + 1) % 3];

	//	if (-currentVertex.z >= z_near && -nextVertex.z >= z_near) {
	//		clippedVertices.push_back(currentVertex);
	//	}
	//	else if (-currentVertex.z >= z_near && -nextVertex.z < z_near) {
	//		clippedVertices.push_back(currentVertex);
	//		Vector3 intersection = currentVertex + (nextVertex - currentVertex) * ((z_near + currentVertex.z) / (currentVertex.z - nextVertex.z));
	//		clippedVertices.push_back(intersection);
	//	}
	//	else if (-currentVertex.z < z_near && -nextVertex.z >= z_near) {
	//		Vector3 intersection = currentVertex + (nextVertex - currentVertex) * ((z_near + currentVertex.z) / (currentVertex.z - nextVertex.z));
	//		clippedVertices.push_back(intersection);
	//	}
	//}

	//if (clippedVertices.size() == 4) {
	//	std::vector<Vector3> triangle1 = { clippedVertices[0], clippedVertices[1], clippedVertices[2] };
	//	std::vector<Vector3> triangle2 = { clippedVertices[0], clippedVertices[2], clippedVertices[3] };
	//	//We can form these two triangles into a triangular mesh and render them using the method from 2.2, thus it is omitted here.
	//}

	//for (int i = 1; i < clippedVertices.size() - 1; i++) {

	//	Vector2 n_p0 = project(clippedVertices[0]);
	//	Vector2 n_p1 = project(clippedVertices[i]);
	//	Vector2 n_p2 = project(clippedVertices[i + 1]);

	//	//then similar with the normal way.

	//	for (int y = 0; y < img.height; y++) {
	//		for (int x = 0; x < img.width; x++) {
	//			Vector3 img_color = Vector3(0.0, 0.0, 0.0);
	//			for (int sub_x = 0; sub_x < 4; sub_x++) {
	//				for (int sub_y = 0; sub_y < 4; sub_y++) {
	//					Vector3 sub_color = Vector3(0.5, 0.5, 0.5);
	//					Vector2 p{ x + 0.125 + sub_x * 0.25, y + 0.125 + sub_y * 0.25 };
	//					auto sign = [](Vector2 p1, Vector2 p2, Vector2 p3) {
	//						return (p1.x - p3.x) * (p2.y - p3.y) - (p2.x - p3.x) * (p1.y - p3.y);
	//					};
	//					bool b1 = sign(p, n_p0, n_p1) < 0.0f;
	//					bool b2 = sign(p, n_p1, n_p2) < 0.0f;
	//					bool b3 = sign(p, n_p2, n_p0) < 0.0f;
	//					if ((b1 == b2) && (b2 == b3)) {
	//						sub_color = Vector3{ color.x, color.y, color.z };
	//					}
	//					img_color = img_color + sub_color;
	//				}
	//			}

	//			img(x, y) = Vector3(img_color.x / 16.0, img_color.y / 16.0, img_color.z / 16.0);
	//		}
	//	}
	//	return img;
	//}
}


Image3 hw_2_2(const std::vector<std::string>& params) {
	// Homework 2.2: render a triangle mesh
	Image3 img(640 /* width */, 480 /* height */);
	Real s = 1; // scaling factor of the view frustrum
	Real z_near = 1e-6; // distance of the near clipping plane
	int scene_id = 0;
	for (int i = 0; i < (int)params.size(); i++) {
		if (params[i] == "-s") s = std::stof(params[++i]);
		else if (params[i] == "-znear") z_near = std::stof(params[++i]);
		else if (params[i] == "-scene_id") scene_id = std::stoi(params[++i]);
	}
	TriangleMesh mesh = meshes[scene_id];
	float a = static_cast<float>(img.width) / static_cast<float>(img.height);
	auto project = [&img, s, a](const Vector3& p) -> Vector2 {
		return { img.width * (-p.x / p.z + s * a) / (2 * s * a), img.height * (p.y / p.z + s) / (2 * s) };
	};

	auto computeBarycentricCoords = [](Vector2 p, Vector2 a, Vector2 b, Vector2 c) -> Vector3 {
		Real detT = ((b.y - c.y) * (a.x - c.x) + (c.x - b.x) * (a.y - c.y));
		Real alpha = ((b.y - c.y) * (p.x - c.x) + (c.x - b.x) * (p.y - c.y)) / detT;
		Real beta = ((c.y - a.y) * (p.x - c.x) + (a.x - c.x) * (p.y - c.y)) / detT;
		return Vector3{ alpha, beta, 1.0 - alpha - beta };
	};

	for (int y = 0; y < img.height; y++) {
		for (int x = 0; x < img.width; x++) {
			Vector3 img_color = Vector3(0.0, 0.0, 0.0);
			for (int sub_x = 0; sub_x < 4; sub_x++) {
				for (int sub_y = 0; sub_y < 4; sub_y++) {
					Vector3 sub_color = Vector3(0.5, 0.5, 0.5);
					Vector2 p{ x + 0.125 + sub_x * 0.25, y + 0.125 + sub_y * 0.25 };
					Real maxDepth = std::numeric_limits<Real>::lowest();
					for (const auto& face : mesh.faces) {
						Vector3 p0 = mesh.vertices[face.x];
						Vector3 p1 = mesh.vertices[face.y];
						Vector3 p2 = mesh.vertices[face.z];

						if (-p0.z < z_near || -p1.z < z_near || -p2.z < z_near) continue;

						Vector3 faceColor = mesh.face_colors[&face - &mesh.faces[0]];
						Vector3 bary = computeBarycentricCoords(p, project(p0), project(p1), project(p2));

						if (bary.x >= 0 && bary.x <= 1 && bary.y >= 0 && bary.y <= 1 && bary.z >= 0 && bary.z <= 1) {
							Real depth = bary.x * p0.z + bary.y * p1.z + bary.z * p2.z;
							if (depth > maxDepth) {
								maxDepth = depth;
								sub_color = faceColor;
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

	////--------------bonus--------------------------
	//// define the number of the blocks and the block size.
	//const int BLOCK_SIZE = img.width / 64;

	////(Due to the time limitation) This place I use a custom design size, but a full HZB algorithm can also implemented with the way like "MIPMAP":
	////Each pixel's depth value is stored in the buffer, akin to standard Z-buffering. Starting from the first level, a new depth value is computed for every 2x2 pixel block, 
	////representing it in the next level's single pixel. 
	////Consequently, the second level has half the resolution of the first. This process is repeated until reaching a 1x1 depth value.
	////To check if an object is occluded, begin at the coarsest level (1x1). 
	////If occluded here, it's occluded at all levels. If not, proceed to the next level, and so on, until the first level is reached.

	//std::vector<std::vector<Real>> ZBuffer(img.width, std::vector<Real>(img.height, std::numeric_limits<Real>::max()));
	//std::vector<std::vector<Real>> HierarchicalZBuffer(img.width / BLOCK_SIZE, std::vector<Real>(img.height / BLOCK_SIZE, std::numeric_limits<Real>::max()));
	//std::vector<std::vector<Real>> HierarchicalZBufferMax(img.width / BLOCK_SIZE, std::vector<Real>(img.height / BLOCK_SIZE, std::numeric_limits<Real>::lowest()));

	//for (const auto& face : mesh.faces) {
	//	Vector3 p0 = mesh.vertices[face.x];
	//	Vector3 p1 = mesh.vertices[face.y];
	//	Vector3 p2 = mesh.vertices[face.z];

	//	if (-p0.z < z_near || -p1.z < z_near || -p2.z < z_near) continue;
	//	Vector3 faceColor = mesh.face_colors[&face - &mesh.faces[0]];

	//	Real maxDepth = std::max({ p0.z, p1.z, p2.z });
	//	Real minDepth = std::min({ p0.z, p1.z, p2.z });

	//	struct BoundingBox {
	//		int minX, minY, maxX, maxY;
	//	};

	//	auto computeTriangleBoundingBox = [](const auto& p0, const auto& p1, const auto& p2) {
	//		BoundingBox bbox;
	//		bbox.minX = std::min({ p0.x, p1.x, p2.x });
	//		bbox.minY = std::min({ p0.y, p1.y, p2.y });
	//		bbox.maxX = std::max({ p0.x, p1.x, p2.x });
	//		bbox.maxY = std::max({ p0.y, p1.y, p2.y });
	//		return bbox;
	//	};

	//	auto bbox = computeTriangleBoundingBox(project(p0), project(p1), project(p2));

	//	for (int blockY = bbox.minY / BLOCK_SIZE; blockY <= bbox.maxY / BLOCK_SIZE; blockY++) {
	//		for (int blockX = bbox.minX / BLOCK_SIZE; blockX <= bbox.maxX / BLOCK_SIZE; blockX++) {

	//			if (maxDepth < HierarchicalZBuffer[blockX][blockY]) continue;

	//			if (minDepth > HierarchicalZBufferMax[blockX][blockY]) {
	//				//rasterization directly:
	//				HierarchicalZBufferMax[blockX][blockY] = minDepth;
	//				for (int y = blockY * BLOCK_SIZE; y < (blockY + 1) * BLOCK_SIZE; y++) {
	//					for (int x = blockX * BLOCK_SIZE; x < (blockX + 1) * BLOCK_SIZE; x++) {
	//						Vector3 img_color = Vector3(0.0, 0.0, 0.0);
	//						for (int sub_x = 0; sub_x < 4; sub_x++) {
	//							for (int sub_y = 0; sub_y < 4; sub_y++) {
	//								Vector3 sub_color = Vector3(0.5, 0.5, 0.5);
	//								Vector2 p{ x + 0.125 + sub_x * 0.25, y + 0.125 + sub_y * 0.25 };
	//								Vector3 bary = computeBarycentricCoords(p, project(p0), project(p1), project(p2));
	//								if (bary.x >= 0 && bary.x <= 1 && bary.y >= 0 && bary.y <= 1 && bary.z >= 0 && bary.z <= 1) {
	//									sub_color = faceColor;
	//								}
	//								img_color = img_color + sub_color;
	//							}
	//						}
	//						img(x, y) = Vector3(img_color.x / 16.0, img_color.y / 16.0, img_color.z / 16.0);
	//					}
	//				}
	//			}
	//			else {
	//				//rasterization in the normal way
	//				for (int y = blockY * BLOCK_SIZE; y < (blockY + 1) * BLOCK_SIZE; y++) {
	//					for (int x = blockX * BLOCK_SIZE; x < (blockX + 1) * BLOCK_SIZE; x++) {
	//						Vector3 img_color = Vector3(0.0, 0.0, 0.0);
	//						for (int sub_x = 0; sub_x < 4; sub_x++) {
	//							for (int sub_y = 0; sub_y < 4; sub_y++) {
	//								Vector3 sub_color = Vector3(0.5, 0.5, 0.5);
	//								Vector2 p{ x + 0.125 + sub_x * 0.25, y + 0.125 + sub_y * 0.25 };
	//								Vector3 bary = computeBarycentricCoords(p, project(p0), project(p1), project(p2));
	//								if (bary.x >= 0 && bary.x <= 1 && bary.y >= 0 && bary.y <= 1 && bary.z >= 0 && bary.z <= 1) {
	//									Real depth = bary.x * p0.z + bary.y * p1.z + bary.z * p2.z;
	//									if (depth > ZBuffer[x][y]) {
	//										ZBuffer[x][y] = depth;
	//										sub_color = faceColor;
	//									}
	//									if (depth > HierarchicalZBufferMax[blockX][blockY]) {
	//										HierarchicalZBufferMax[blockX][blockY] = depth;
	//									}
	//									if (depth < HierarchicalZBuffer[blockX][blockY]) {
	//										HierarchicalZBuffer[blockX][blockY] = depth;
	//									}
	//								}
	//								img_color = img_color + sub_color;
	//							}
	//						}
	//						img(x, y) = Vector3(img_color.x / 16.0, img_color.y / 16.0, img_color.z / 16.0);
	//					}
	//				}
	//			}
	//		}
	//	}
	//}
	//return img;
}

Image3 hw_2_3(const std::vector<std::string>& params) {
	// Homework 2.3: render a triangle mesh with vertex colors

	Image3 img(640 /* width */, 480 /* height */);

	Real s = 1; // scaling factor of the view frustrum
	Real z_near = 1e-6; // distance of the near clipping plane
	int scene_id = 0;
	for (int i = 0; i < (int)params.size(); i++) {
		if (params[i] == "-s") {
			s = std::stof(params[++i]);
		}
		else if (params[i] == "-znear") {
			z_near = std::stof(params[++i]);
		}
		else if (params[i] == "-scene_id") {
			scene_id = std::stoi(params[++i]);
		}
	}

	TriangleMesh mesh = meshes[scene_id];

	float a = static_cast<float>(img.width) / static_cast<float>(img.height);
	auto project = [&img, s, a](const Vector3& p) -> Vector2 {
		return { img.width * (-p.x / p.z + s * a) / (2 * s * a), img.height * (p.y / p.z + s) / (2 * s) };
	};
	auto computeBarycentricCoords = [](Vector2 p, Vector2 a, Vector2 b, Vector2 c) -> Vector3 {
		Real detT = ((b.y - c.y) * (a.x - c.x) + (c.x - b.x) * (a.y - c.y));
		Real alpha = ((b.y - c.y) * (p.x - c.x) + (c.x - b.x) * (p.y - c.y)) / detT;
		Real beta = ((c.y - a.y) * (p.x - c.x) + (a.x - c.x) * (p.y - c.y)) / detT;
		return Vector3{ alpha, beta, 1.0 - alpha - beta };
	};

	for (int y = 0; y < img.height; y++) {
		for (int x = 0; x < img.width; x++) {
			Vector3 img_color = Vector3(0.0, 0.0, 0.0);
			for (int sub_x = 0; sub_x < 4; sub_x++) {
				for (int sub_y = 0; sub_y < 4; sub_y++) {
					Vector3 sub_color = Vector3(0.5, 0.5, 0.5);
					Vector2 p{ x + 0.125 + sub_x * 0.25, y + 0.125 + sub_y * 0.25 };
					Real maxDepth = std::numeric_limits<Real>::lowest();
					for (const auto& face : mesh.faces) {
						Vector3 p0 = mesh.vertices[face.x];
						Vector3 p1 = mesh.vertices[face.y];
						Vector3 p2 = mesh.vertices[face.z];

						if (-p0.z < z_near || -p1.z < z_near || -p2.z < z_near) continue;

						Vector3 color0 = mesh.vertex_colors[face.x];
						Vector3 color1 = mesh.vertex_colors[face.y];
						Vector3 color2 = mesh.vertex_colors[face.z];

						auto pro = [](const Vector3& p) -> Vector2 {
							return Vector2{ -p.x / p.z, -p.y / p.z };
						};
						Vector3 bary = computeBarycentricCoords(p, project(p0), project(p1), project(p2));

						if (bary.x >= 0 && bary.x <= 1 && bary.y >= 0 && bary.y <= 1 && bary.z >= 0 && bary.z <= 1) {
							Real depth = bary.x * p0.z + bary.y * p1.z + bary.z * p2.z;
							if (depth > maxDepth) {
								maxDepth = depth;
								sub_color = bary.x * color0 + bary.y * color1 + bary.z * color2;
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

Image3 hw_2_4(const std::vector<std::string>& params) {
	// Homework 2.4: render a scene with transformation
	if (params.size() == 0) return Image3(0, 0);
	Scene scene = parse_scene(params[0]);
	std::cout << scene << std::endl;

	Image3 img(scene.camera.resolution.x, scene.camera.resolution.y);
	Real s = scene.camera.s;
	Real z_near = scene.camera.z_near;
	float a = static_cast<float>(img.width) / static_cast<float>(img.height);

	Matrix4x4 projectionMatrix(
		img.width / (2 * s * a), 0.0, 0.0, img.width / 2.0,
		0.0, -img.height / (2 * s), 0.0, img.height / 2.0,
		0.0, 0.0, 1.0, 0.0,
		0.0, 0.0, 0.0, 1.0
	);

	Matrix4x4 perspectiveMatrix(
		1.0, 0.0, 0.0, 0.0,
		0.0, 1.0, 0.0, 0.0,
		0.0, 0.0, 0.0, 1.0,
		0.0, 0.0, -1.0, 0.0
	);

	auto computeBarycentricCoords = [](Vector2 p, Vector3 a, Vector3 b, Vector3 c) -> Vector3 {
		Real detT = ((b.y - c.y) * (a.x - c.x) + (c.x - b.x) * (a.y - c.y));
		Real alpha = ((b.y - c.y) * (p.x - c.x) + (c.x - b.x) * (p.y - c.y)) / detT;
		Real beta = ((c.y - a.y) * (p.x - c.x) + (a.x - c.x) * (p.y - c.y)) / detT;
		return Vector3{ alpha, beta, 1.0 - alpha - beta };
	};

	Matrix4x4 mm = projectionMatrix * perspectiveMatrix * inverse(scene.camera.cam_to_world); 

	// Precompute transformed vertices for each mesh
	std::vector<std::vector<Vector3>> transformedMeshVertices;
	for (const auto& mesh : scene.meshes) {
		std::vector<Vector3> transformedVertices;
		Matrix4x4 m = mm * mesh.model_matrix;
		for (const auto& vertex : mesh.vertices) {
			Vector4 point(vertex.x, vertex.y, vertex.z, 1.0);
			Vector4 result;
			for (int i = 0; i < 4; ++i)
				result[i] = m(i, 0) * point[0] + m(i, 1) * point[1] + m(i, 2) * point[2] + m(i, 3) * point[3];
			transformedVertices.push_back(Vector3(result[0] / result[3], result[1] / result[3], result[2] / result[3]));
		}
		transformedMeshVertices.push_back(std::move(transformedVertices));
	}

	/*auto transform = [&](const Vector3& vertex, const Matrix4x4& matrix) -> Vector3 {
		Matrix4x4 m = Matrix4x4(mm * matrix);
		Vector4 point(vertex.x, vertex.y, vertex.z, 1.0);
		Vector4 result;
		for (int i = 0; i < 4; ++i)
			result[i] = m(i, 0) * point[0] + m(i, 1) * point[1] + m(i, 2) * point[2] + m(i, 3) * point[3];
		return Vector3(result[0] / result[3], result[1] / result[3], result[2] / result[3]);
	};*/

	for (int y = 0; y < img.height; y++) {
		for (int x = 0; x < img.width; x++) {
			Vector3 img_color = Vector3(0.0, 0.0, 0.0);
			for (int sub_x = 0; sub_x < 4; sub_x++) {
				for (int sub_y = 0; sub_y < 4; sub_y++) {
					Vector3 sub_color = scene.background;
					Vector2 p{ x + 0.125 + sub_x * 0.25, y + 0.125 + sub_y * 0.25 };
					Real maxDepth = std::numeric_limits<Real>::lowest();
					for (size_t meshIndex = 0; meshIndex < scene.meshes.size(); ++meshIndex) {
						const auto& mesh = scene.meshes[meshIndex];
						for (const auto& face : mesh.faces) {
							const Vector3& p0 = transformedMeshVertices[meshIndex][face.x];
							const Vector3& p1 = transformedMeshVertices[meshIndex][face.y];
							const Vector3& p2 = transformedMeshVertices[meshIndex][face.z];

							if (p0.z < scene.camera.z_near || p1.z < scene.camera.z_near || p2.z < scene.camera.z_near) continue;

							Vector3 color0 = mesh.vertex_colors[face.x];
							Vector3 color1 = mesh.vertex_colors[face.y];
							Vector3 color2 = mesh.vertex_colors[face.z];

							Vector3 bary = computeBarycentricCoords(p, p0, p1, p2);

							if (bary.x >= 0 && bary.x <= 1 && bary.y >= 0 && bary.y <= 1 && bary.z >= 0 && bary.z <= 1) {
								Real depth = bary.x * p0.z + bary.y * p1.z + bary.z * p2.z;
								if (depth > maxDepth) {
									maxDepth = depth;
									sub_color = bary.x * color0 + bary.y * color1 + bary.z * color2;
								}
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

