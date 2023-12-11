#include "hw3.h"
#include "3rdparty/glad.h" // needs to be included before GLFW!
#include "3rdparty/glfw/include/GLFW/glfw3.h"
#include "hw3_scenes.h"
#include "3rdparty/glm-master/glm/glm.hpp"
#include "3rdparty/glm-master/glm/gtc/type_ptr.hpp"
#include "3rdparty/stb_image.h"
using namespace hw3;

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
	glViewport(0, 0, width, height);
}
float deltaTime = 0.0f;
float lastFrame = 0.0f;
glm::vec3 cameraPos = glm::vec3(0.0f, 0.0f, 0.0f);
glm::vec3 cameraFront = glm::vec3(0.0f, 0.0f, -1.0f);
glm::vec3 cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);

void processInput(GLFWwindow* window) {
	float cameraSpeed = static_cast<float>(2 * deltaTime);
	if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
		cameraPos += cameraSpeed * cameraFront;
	if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
		cameraPos -= cameraSpeed * cameraFront;
	if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
		cameraPos -= glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed;
	if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
		cameraPos += glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed;
	if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
		glfwSetWindowShouldClose(window, true);
}

const char* vertexShaderSource = "#version 330 core\n"
"layout (location = 0) in vec3 aPos;\n"
"void main()\n"
"{\n"
"   gl_Position = vec4(aPos.x, aPos.y, aPos.z, 1.0);\n"
"}\0";
const char* fragmentShaderSource = "#version 330 core\n"
"out vec4 FragColor;\n"
"void main()\n"
"{\n"
"   FragColor = vec4(0.9f, 0.6f, 0.1f, 1.0f);\n"
"}\n\0";
const char* vertexShaderRotate = "#version 330 core\n"
"layout (location = 0) in vec3 aPos;\n"
"uniform float time;\n"
"void main() {\n"
"    float angle = time;\n"
"    mat4 rotationMatrix = mat4(1.0f);\n"
"    rotationMatrix[0][0] = cos(angle);\n"
"    rotationMatrix[0][1] = -sin(angle);\n"
"    rotationMatrix[1][0] = sin(angle);\n"
"    rotationMatrix[1][1] = cos(angle);\n"
"    vec4 rotatedPosition = rotationMatrix * vec4(aPos, 1.0);\n"
"    gl_Position = rotatedPosition;\n"
"}\0";
const char* vertexShaderSource3D = "#version 330 core\n"
"layout (location = 0) in vec3 aPos;\n"
"layout (location = 1) in vec3 aColor;\n"
"layout (location = 2) in vec2 aMap;\n"
"uniform mat4 m_clip;\n"
"out vec4 transformedPosition;\n"
"out vec3 vertexColor;\n"
"out vec2 vertexMap;\n"
"void main()\n"
"{\n"
"	transformedPosition = m_clip * vec4(aPos.x, aPos.y, aPos.z, 1.0);\n"
"   gl_Position = transformedPosition;\n"
"   vertexColor = aColor;\n"
"   vertexMap = aMap;\n"
"}\0";
const char* fragmentShader3D = "#version 330 core\n"
"in vec3 vertexColor;\n"
"in vec2 vertexMap;\n"
"out vec4 FragColor;\n"
"uniform sampler2D ourTexture;\n"
"void main()\n"
"{\n"
"   FragColor = vec4(vertexColor,1.0);\n"
"}\n\0";
const char* vertexShaderSource3D_texture = "#version 330 core\n"
"layout (location = 0) in vec3 aPos;\n"
"layout (location = 1) in vec3 aColor;\n"
"layout (location = 2) in vec2 aMap;\n"
"uniform mat4 m_clip;\n"
"out vec4 transformedPosition;\n"
"out vec3 vertexColor;\n"
"out vec2 vertexMap;\n"
"void main()\n"
"{\n"
"	transformedPosition = m_clip * vec4(aPos.x, aPos.y, aPos.z, 1.0);\n"
"   gl_Position = transformedPosition;\n"
"   vertexColor = aColor;\n"
"   vertexMap = aMap;\n"
"}\0";
const char* fragmentShader3D_texture = "#version 330 core\n"
"in vec3 vertexColor;\n"
"in vec2 vertexMap;\n"
"out vec4 FragColor;\n"
"uniform sampler2D ourTexture;\n"
"void main()\n"
"{\n"
"   FragColor = texture(ourTexture, vertexMap);\n"
"}\n\0";
const char* vertexShaderLight = "#version 330 core\n"
"layout (location = 0) in vec3 aPos;\n"
"layout (location = 1) in vec3 aColor;\n"
"layout (location = 2) in vec2 aMap;\n"
"layout (location = 3) in vec3 aNormal;\n"
"uniform mat4 m_clip;\n"
"out vec4 transformedPosition;\n"
"out vec3 vertexColor;\n"
"out vec2 vertexMap;\n"
"out vec3 vertexNormal;"
"out vec3 FragPos;\n"
"void main()\n"
"{\n"
"	FragPos = aPos;\n"
"	transformedPosition = m_clip * vec4(aPos.x, aPos.y, aPos.z, 1.0);\n"
"   gl_Position = transformedPosition;\n"
"   vertexColor = aColor;\n"
"   vertexMap = aMap;\n"
"	vertexNormal = aNormal;\n"
"}\0";
const char* fragmentShaderLight = "#version 330 core\n"
"in vec3 vertexColor;\n"
"in vec2 vertexMap;\n"
"in vec3 vertexNormal;\n"
"in vec3 FragPos;\n"
"out vec4 FragColor;\n"
"uniform sampler2D ourTexture;\n"
"const vec3 lightDir = vec3(1.0, 1.0, 1.0);\n"
"uniform vec3 viewPos;\n"
"const float ambientStrength = 0.1;\n"
"const float specularStrength = 0.5;\n"
"void main()\n"
"{\n"
"   vec3 textureColor = texture(ourTexture, vertexMap).rgb;\n"
//"   vec3 textureColor = vertexColor;\n"
"	vec3 norm = normalize(vertexNormal);\n"
"	vec3 lightDirection = normalize(-lightDir);\n"

"	vec3 ambient = ambientStrength * textureColor;\n"

"	float diff = max(dot(norm, lightDirection), 0.0);\n"
"	vec3 diffuse = diff * textureColor;\n"

"	vec3 viewDir = normalize(viewPos - FragPos);\n"
"	vec3 reflectDir = reflect(-lightDirection, norm);\n"
"	float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32);\n"
"	vec3 specular = specularStrength * spec * vec3(1.0);\n"

"	vec3 result = ambient + diffuse + specular;\n"
"	FragColor = vec4(result, 1.0);\n"
"}\n\0";

const char* fragmentShaderLightAnimation = "#version 330 core\n"
"in vec3 vertexColor;\n"
"in vec2 vertexMap;\n"
"in vec3 vertexNormal;\n"
"in vec3 FragPos;\n"
"out vec4 FragColor;\n"
"uniform sampler2D ourTexture;\n"
"uniform vec3 lightDir;\n"
"uniform vec3 viewPos;\n"
"const float ambientStrength = 0.1;\n"
"const float specularStrength = 0.5;\n"
"void main()\n"
"{\n"
//"   vec3 textureColor = texture(ourTexture, vertexMap).rgb;\n"
"   vec3 textureColor = vertexColor;\n"
"	vec3 norm = normalize(vertexNormal);\n"
"	vec3 lightDirection = normalize(-lightDir);\n"

"	vec3 ambient = ambientStrength * textureColor;\n"

"	float diff = max(dot(norm, lightDirection), 0.0);\n"
"	vec3 diffuse = diff * textureColor;\n"

"	vec3 viewDir = normalize(viewPos - FragPos);\n"
"	vec3 reflectDir = reflect(-lightDirection, norm);\n"
"	float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32);\n"
"	vec3 specular = specularStrength * spec * vec3(1.0);\n"

"	vec3 result = ambient + diffuse + specular;\n"
"	FragColor = vec4(result, 1.0);\n"
"}\n\0";

const char* fragmentShaderLights = "#version 330 core\n"
"in vec3 vertexColor;\n"
"in vec2 vertexMap;\n"
"in vec3 vertexNormal;\n"
"in vec3 FragPos;\n"
"uniform vec3 lightDir;\n"
"out vec4 FragColor;\n"
"uniform sampler2D ourTexture;\n"
"uniform vec3 viewPos;\n"
"\n"
"struct PointLight {\n"
"    vec3 position;\n"
"    vec3 ambient;\n"
"    vec3 diffuse;\n"
"    vec3 specular;\n"
"    float constant;\n"
"    float linear;\n"
"    float quadratic;\n"
"};\n"
"\n"
"struct SpotLight {\n"
"    vec3 position;\n"
"    vec3 direction;\n"
"    float cutOff;\n"
"    float outerCutOff;\n"
"    vec3 ambient;\n"
"    vec3 diffuse;\n"
"    vec3 specular;\n"
"    float constant;\n"
"    float linear;\n"
"    float quadratic;\n"
"};\n"
"\n"
"PointLight pointLight = PointLight(\n"
"    vec3(1.2, 1.0, -2.0),\n"
"    vec3(0.1, 0.1, 0.1),\n"
"    vec3(0.8, 0.8, 0.8),\n"
"    vec3(1.0, 1.0, 1.0),\n"
"    1.0, 0.00045, 0.000075\n"
");\n"
"\n"
"SpotLight spotLight = SpotLight(\n"
"    vec3(0.0, 0.0, -2.0),\n"
"    vec3(0.0, 0.0, -1.0),\n"
"    cos(radians(12.5)),\n"
"    cos(radians(17.5)),\n"
"    vec3(0.0, 0.0, 0.0),\n"
"    vec3(0.9, 0.9, 0.9),\n"
"    vec3(1.0, 1.0, 1.0),\n"
"    1.0, 0.00045, 0.000075\n"
");\n"
"\n"
"vec3 CalculatePointLight(PointLight light, vec3 norm, vec3 fragPos, vec3 viewDir, vec3 textureColor);\n"
"vec3 CalculateSpotLight(SpotLight light, vec3 norm, vec3 fragPos, vec3 viewDir, vec3 textureColor);\n"
"\n"
"void main() {\n"
"    vec3 norm = normalize(vertexNormal);\n"
"    vec3 viewDir = normalize(viewPos - FragPos);\n"
"    vec3 textureColor = texture(ourTexture, vertexMap).rgb;\n"
"    \n"
"    vec3 ambient = 0.1 * textureColor;\n"
"\n"
"    vec3 pointLightEffect = CalculatePointLight(pointLight, norm, FragPos, viewDir, textureColor);\n"
"    vec3 spotLightEffect = CalculateSpotLight(spotLight, norm, FragPos, viewDir, textureColor);\n"
"\n"
"    vec3 result = ambient + pointLightEffect + spotLightEffect;\n"
"    FragColor = vec4(result, 1.0);\n"
"}\n"
"\n"
"vec3 CalculatePointLight(PointLight light, vec3 norm, vec3 fragPos, vec3 viewDir, vec3 textureColor) {\n"
"	vec3 lightDir = normalize(light.position - fragPos);\n"
"	float diff = max(dot(norm, lightDir), 0.0);\n"
"	vec3 diffuse = light.diffuse * diff * textureColor;\n"
"	vec3 reflectDir = reflect(-lightDir, norm);\n"
"	float spec = 0.5 * pow(max(dot(viewDir, reflectDir), 0.0), 32);\n"
"	vec3 specular = light.specular * spec;\n"
"	float distance = length(light.position - fragPos);\n"
"	float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * distance * distance);\n"
//"	float attenuation = 1.0;\n"
"	vec3 ambient = light.ambient * textureColor;\n"
"	vec3 phong = (ambient + diffuse + specular) * attenuation;\n"
"	return phong;\n"
"}\n"
"\n"
"vec3 CalculateSpotLight(SpotLight light, vec3 norm, vec3 fragPos, vec3 viewDir, vec3 textureColor) {\n"
"	vec3 lightDir = normalize(light.position - fragPos);\n"
"	float diff = max(dot(norm, lightDir), 0.0);\n"
"	vec3 diffuse = light.diffuse * diff * textureColor;\n"
"	vec3 reflectDir = reflect(-lightDir, norm);\n"
"	float spec = 0.5 * pow(max(dot(viewDir, reflectDir), 0.0), 32);\n"
"	vec3 specular = light.specular * spec;\n"
"	float distance = length(light.position - fragPos);\n"
"	float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * distance * distance);\n"
//"	float attenuation = 1.0;\n"
"	float theta = dot(lightDir, normalize(-light.direction));\n"
"	float epsilon = light.cutOff - light.outerCutOff;\n"
"	float intensity = clamp((theta - light.outerCutOff) / epsilon, 0.0, 1.0);\n"
"	vec3 ambient = light.ambient * textureColor;\n"
"	vec3 phong = (ambient + diffuse + specular) * attenuation * intensity;\n"
"	return phong;\n"
"}\n"
"\0";

void hw_3_1(const std::vector<std::string>& params) {
	glfwInit();
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	const unsigned int SCR_WIDTH = 800;
	const unsigned int SCR_HEIGHT = 600;

	GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "LearnOpenGL", NULL, NULL);
	if (window == NULL) {
		std::cout << "Failed to create GLFW window" << std::endl;
		glfwTerminate();
		return;
	}
	glfwMakeContextCurrent(window);
	glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

	if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
		std::cout << "Failed to initialize GLAD" << std::endl;
		return;
	}

	while (!glfwWindowShouldClose(window)) {
		processInput(window);
		glClearColor(0.6f, 0.3f, 0.9f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT);
		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	glfwTerminate();
	return;
}

void hw_3_2(const std::vector<std::string>& params) {
	glfwInit();
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	const unsigned int SCR_WIDTH = 800;
	const unsigned int SCR_HEIGHT = 600;

	GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "LearnOpenGL", NULL, NULL);
	if (window == NULL) {
		std::cout << "Failed to create GLFW window" << std::endl;
		glfwTerminate();
		return;
	}
	glfwMakeContextCurrent(window);
	glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

	if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
		std::cout << "Failed to initialize GLAD" << std::endl;
		return;
	}

	unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
	glShaderSource(vertexShader, 1, &vertexShaderRotate, NULL);
	glCompileShader(vertexShader);
	int success;
	char infoLog[512];
	glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
	if (!success) {
		glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
		std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\\n" << infoLog << std::endl;
	}

	unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
	glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
	glCompileShader(fragmentShader);
	glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
	if (!success) {
		glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
		std::cout << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
	}

	unsigned int shaderProgram = glCreateProgram();
	glAttachShader(shaderProgram, vertexShader);
	glAttachShader(shaderProgram, fragmentShader);
	glLinkProgram(shaderProgram);
	glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
	if (!success) {
		glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
		std::cout << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
	}
	glDeleteShader(vertexShader);
	glDeleteShader(fragmentShader);

	float vertices[] = {
		-0.5f, -0.5f, 0.0f, // left  
		 0.5f, -0.5f, 0.0f, // right 
		 0.0f,  0.5f, 0.0f  // top   
	};

	unsigned int VBO, VAO;
	glGenVertexArrays(1, &VAO);
	glGenBuffers(1, &VBO);
	glBindVertexArray(VAO);

	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);


	while (!glfwWindowShouldClose(window)) {
		processInput(window);
		glClearColor(0.6f, 0.3f, 0.9f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT);

		glUseProgram(shaderProgram);
		float timeValue = glfwGetTime();
		int timeLocation = glGetUniformLocation(shaderProgram, "time");
		glUniform1f(timeLocation, timeValue);

		glBindVertexArray(VAO);
		glDrawArrays(GL_TRIANGLES, 0, 3);

		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	glDeleteVertexArrays(1, &VAO);
	glDeleteBuffers(1, &VBO);
	glDeleteProgram(shaderProgram);

	glfwTerminate();
	return;
}

void hw_3_3(const std::vector<std::string>& params) {
	if (params.size() == 0) return;
	Scene scene = parse_scene(params[0]);
	const unsigned int SCR_WIDTH = scene.camera.resolution.x;
	const unsigned int SCR_HEIGHT = scene.camera.resolution.y;
	float s = scene.camera.s;
	float z_near = scene.camera.z_near;
	float z_far = scene.camera.z_far;
	float a = float(SCR_WIDTH) / float(SCR_HEIGHT);
	std::vector<float> vertices, colors, uvmap;
	std::vector<unsigned int> indices;
	unsigned int vertexOffset = 0;
	//Matrix4x4f i_camera = inverse(scene.camera.cam_to_world);
	glm::mat4 cam_to_world;
	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 4; j++) {
			cam_to_world[i][j] = scene.camera.cam_to_world(j, i);
			//std::cout << scene.camera.cam_to_world(i, j) << std::endl;
		}
	}
	cameraPos = glm::vec3(cam_to_world[3][0], cam_to_world[3][1], cam_to_world[3][2]);
	glm::mat4 view = glm::inverse(cam_to_world);
	cameraFront = glm::vec3(-cam_to_world[2][0], -cam_to_world[2][1], -cam_to_world[2][2]);
	cameraUp = glm::vec3(cam_to_world[1][0], cam_to_world[1][1], cam_to_world[1][2]);
	for (const auto& mesh : scene.meshes) {
		for (const auto& vertex : mesh.vertices) {
			//std::cout << vertex << std::endl;
			//Vector4f trans_vertex = i_camera * mesh.model_matrix * Vector4f(vertex.x, vertex.y, vertex.z, 1.0f);
			Vector4f trans_vertex = mesh.model_matrix * Vector4f(vertex.x, vertex.y, vertex.z, 1.0f);
			vertices.push_back(trans_vertex.x / trans_vertex.w);
			vertices.push_back(trans_vertex.y / trans_vertex.w);
			vertices.push_back(trans_vertex.z / trans_vertex.w);
		}
		for (const auto& face : mesh.faces) {
			//std::cout << face << std::endl;
			indices.push_back(face.x + vertexOffset);
			indices.push_back(face.y + vertexOffset);
			indices.push_back(face.z + vertexOffset);
		}
		for (int i = 0; i < mesh.vertex_colors.size(); i++) {
			colors.push_back(mesh.vertex_colors[i].x);
			colors.push_back(mesh.vertex_colors[i].y);
			colors.push_back(mesh.vertex_colors[i].z);
		}
		for (int i = 0; i < mesh.uvs.size(); i++) {
			uvmap.push_back(mesh.uvs[i].x);
			uvmap.push_back(-mesh.uvs[i].y);
		}
		vertexOffset += mesh.vertices.size();
	}

	glfwInit();
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	glfwWindowHint(GLFW_SRGB_CAPABLE, GL_TRUE);

	GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "LearnOpenGL", NULL, NULL);
	if (window == NULL) {
		std::cout << "Failed to create GLFW window" << std::endl;
		glfwTerminate();
		return;
	}
	glfwMakeContextCurrent(window);
	glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

	if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
		std::cout << "Failed to initialize GLAD" << std::endl;
		return;
	}

	unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
	glShaderSource(vertexShader, 1, &vertexShaderSource3D_texture, NULL);
	glCompileShader(vertexShader);
	int success;
	char infoLog[512];
	glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
	if (!success) {
		glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
		std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\\n" << infoLog << std::endl;
	}

	unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
	glShaderSource(fragmentShader, 1, &fragmentShader3D_texture, NULL);
	glCompileShader(fragmentShader);
	glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
	if (!success) {
		glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
		std::cout << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
	}

	unsigned int shaderProgram = glCreateProgram();
	glAttachShader(shaderProgram, vertexShader);
	glAttachShader(shaderProgram, fragmentShader);
	glLinkProgram(shaderProgram);
	glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
	if (!success) {
		glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
		std::cout << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
	}
	glDeleteShader(vertexShader);
	glDeleteShader(fragmentShader);

	unsigned int texture;
	glGenTextures(1, &texture);
	glBindTexture(GL_TEXTURE_2D, texture);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

	int width, height, nrChannels;
	unsigned char* data = stbi_load("../scenes/hw3/buddha.jpg", &width, &height, &nrChannels, 0);
	if (data) {
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
		glGenerateMipmap(GL_TEXTURE_2D);
	}
	else {
		std::cout << "Failed to load texture" << std::endl;
	}
	stbi_image_free(data);

	unsigned int VBO, VBO_color, VBO_uv, VAO, EBO;
	glGenVertexArrays(1, &VAO);
	glBindVertexArray(VAO);

	glGenBuffers(1, &VBO);
	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);

	glGenBuffers(1, &EBO);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

	glGenBuffers(1, &VBO_color);
	glBindBuffer(GL_ARRAY_BUFFER, VBO_color);
	glBufferData(GL_ARRAY_BUFFER, colors.size() * sizeof(float), colors.data(), GL_STATIC_DRAW);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(1);

	glGenBuffers(1, &VBO_uv);
	glBindBuffer(GL_ARRAY_BUFFER, VBO_uv);
	glBufferData(GL_ARRAY_BUFFER, uvmap.size() * sizeof(float), uvmap.data(), GL_STATIC_DRAW);
	glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(2);

	glBindVertexArray(0);

	glEnable(GL_DEPTH_TEST);
	//glDisable(GL_CULL_FACE);
	//glEnable(GL_FRAMEBUFFER_SRGB);

	while (!glfwWindowShouldClose(window)) {

		float currentFrame = static_cast<float>(glfwGetTime());
		deltaTime = currentFrame - lastFrame;
		lastFrame = currentFrame;

		processInput(window);
		glClearColor(scene.background.x, scene.background.y, scene.background.z, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		glUseProgram(shaderProgram);
		float fov = 2.0f * glm::atan(s);
		glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
		glm::mat4 m_clip = glm::perspective(fov, a, z_near, z_far) * view;
		int clipLocation = glGetUniformLocation(shaderProgram, "m_clip");
		glUniformMatrix4fv(clipLocation, 1, GL_FALSE, glm::value_ptr(m_clip));
		glBindTexture(GL_TEXTURE_2D, texture);
		glBindVertexArray(VAO);
		glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_INT, 0);
		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	glDeleteVertexArrays(1, &VAO);
	glDeleteBuffers(1, &VBO);
	glDeleteBuffers(1, &VBO_color);
	glDeleteBuffers(1, &EBO);
	glDeleteProgram(shaderProgram);

	glfwTerminate();
	return;

}

void hw_3_4(const std::vector<std::string>& params) {
	if (params.size() == 0) return;
	Scene scene = parse_scene(params[0]);
	const unsigned int SCR_WIDTH = scene.camera.resolution.x;
	const unsigned int SCR_HEIGHT = scene.camera.resolution.y;
	float s = scene.camera.s;
	float z_near = scene.camera.z_near;
	float z_far = scene.camera.z_far;
	float a = float(SCR_WIDTH) / float(SCR_HEIGHT);
	std::vector<float> vertices, colors, uvmap, normals;
	std::vector<unsigned int> indices;
	unsigned int vertexOffset = 0;
	glm::mat4 cam_to_world;
	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 4; j++) {
			cam_to_world[i][j] = scene.camera.cam_to_world(j, i);
		}
	}
	cameraPos = glm::vec3(cam_to_world[3][0], cam_to_world[3][1], cam_to_world[3][2]);
	glm::mat4 view = glm::inverse(cam_to_world);
	cameraFront = glm::vec3(-cam_to_world[2][0], -cam_to_world[2][1], -cam_to_world[2][2]);
	cameraUp = glm::vec3(cam_to_world[1][0], cam_to_world[1][1], cam_to_world[1][2]);
	for (const auto& mesh : scene.meshes) {
		for (const auto& vertex : mesh.vertices) {
			Vector4f trans_vertex = mesh.model_matrix * Vector4f(vertex.x, vertex.y, vertex.z, 1.0f);
			vertices.push_back(trans_vertex.x / trans_vertex.w);
			vertices.push_back(trans_vertex.y / trans_vertex.w);
			vertices.push_back(trans_vertex.z / trans_vertex.w);
		}
		for (const auto& face : mesh.faces) {
			indices.push_back(face.x + vertexOffset);
			indices.push_back(face.y + vertexOffset);
			indices.push_back(face.z + vertexOffset);
		}
		for (int i = 0; i < mesh.vertex_colors.size(); i++) {
			colors.push_back(mesh.vertex_colors[i].x);
			colors.push_back(mesh.vertex_colors[i].y);
			colors.push_back(mesh.vertex_colors[i].z);
		}
		for (int i = 0; i < mesh.uvs.size(); i++) {
			uvmap.push_back(mesh.uvs[i].x);
			uvmap.push_back(-mesh.uvs[i].y);
		}
		for (int i = 0; i < mesh.vertex_normals.size(); i++) {
			normals.push_back(mesh.vertex_normals[i].x);
			normals.push_back(mesh.vertex_normals[i].y);
			normals.push_back(mesh.vertex_normals[i].z);
		}
		vertexOffset += mesh.vertices.size();
	}

	glfwInit();
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	glfwWindowHint(GLFW_SRGB_CAPABLE, GL_TRUE);

	GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "LearnOpenGL", NULL, NULL);
	if (window == NULL) {
		std::cout << "Failed to create GLFW window" << std::endl;
		glfwTerminate();
		return;
	}
	glfwMakeContextCurrent(window);
	glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

	if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
		std::cout << "Failed to initialize GLAD" << std::endl;
		return;
	}

	unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
	glShaderSource(vertexShader, 1, &vertexShaderLight, NULL);
	glCompileShader(vertexShader);
	int success;
	char infoLog[512];
	glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
	if (!success) {
		glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
		std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\\n" << infoLog << std::endl;
	}

	unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
	glShaderSource(fragmentShader, 1, &fragmentShaderLight, NULL);
	glCompileShader(fragmentShader);
	glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
	if (!success) {
		glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
		std::cout << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
	}

	unsigned int shaderProgram = glCreateProgram();
	glAttachShader(shaderProgram, vertexShader);
	glAttachShader(shaderProgram, fragmentShader);
	glLinkProgram(shaderProgram);
	glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
	if (!success) {
		glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
		std::cout << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
	}
	glDeleteShader(vertexShader);
	glDeleteShader(fragmentShader);

	unsigned int texture;
	glGenTextures(1, &texture);
	glBindTexture(GL_TEXTURE_2D, texture);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

	int width, height, nrChannels;
	unsigned char* data = stbi_load("../scenes/hw3/bake.jpg", &width, &height, &nrChannels, 0);
	if (data) {
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
		glGenerateMipmap(GL_TEXTURE_2D);
	}
	else {
		std::cout << "Failed to load texture" << std::endl;
	}
	stbi_image_free(data);

	unsigned int VBO, VBO_color, VBO_uv, VBO_normal, VAO, EBO;
	glGenVertexArrays(1, &VAO);
	glBindVertexArray(VAO);

	glGenBuffers(1, &VBO);
	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);

	glGenBuffers(1, &EBO);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

	glGenBuffers(1, &VBO_color);
	glBindBuffer(GL_ARRAY_BUFFER, VBO_color);
	glBufferData(GL_ARRAY_BUFFER, colors.size() * sizeof(float), colors.data(), GL_STATIC_DRAW);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(1);

	glGenBuffers(1, &VBO_uv);
	glBindBuffer(GL_ARRAY_BUFFER, VBO_uv);
	glBufferData(GL_ARRAY_BUFFER, uvmap.size() * sizeof(float), uvmap.data(), GL_STATIC_DRAW);
	glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(2);

	glGenBuffers(1, &VBO_normal);
	glBindBuffer(GL_ARRAY_BUFFER, VBO_normal);
	glBufferData(GL_ARRAY_BUFFER, normals.size() * sizeof(float), normals.data(), GL_STATIC_DRAW);
	glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(3);

	glBindVertexArray(0);

	glEnable(GL_DEPTH_TEST);
	//glEnable(GL_FRAMEBUFFER_SRGB);

	while (!glfwWindowShouldClose(window)) {

		float currentFrame = static_cast<float>(glfwGetTime());
		deltaTime = currentFrame - lastFrame;
		lastFrame = currentFrame;

		processInput(window);
		glClearColor(scene.background.x, scene.background.y, scene.background.z, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		glUseProgram(shaderProgram);
		float fov = 2.0f * glm::atan(s);
		glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
		glm::mat4 m_clip = glm::perspective(fov, a, z_near, z_far) * view;
		int clipLocation = glGetUniformLocation(shaderProgram, "m_clip");
		glUniformMatrix4fv(clipLocation, 1, GL_FALSE, glm::value_ptr(m_clip));

		glm::vec3 lightDir = glm::vec3(1 * glm::sin(lastFrame), 1 * glm::cos(lastFrame), 1);
		int lightLocation = glGetUniformLocation(shaderProgram, "lightDir");
		glUniform3fv(lightLocation, 1, glm::value_ptr(lightDir));

		int viewLocation = glGetUniformLocation(shaderProgram, "viewPos");
		glUniform3fv(viewLocation, 1, glm::value_ptr(cameraPos));

		glBindTexture(GL_TEXTURE_2D, texture);
		glBindVertexArray(VAO);
		glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_INT, 0);
		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	glDeleteVertexArrays(1, &VAO);
	glDeleteBuffers(1, &VBO);
	glDeleteBuffers(1, &VBO_color);
	glDeleteBuffers(1, &EBO);
	glDeleteProgram(shaderProgram);

	glfwTerminate();
	return;
}
