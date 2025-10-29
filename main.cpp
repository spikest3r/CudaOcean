#define GLM_FORCE_PACKED
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#include "cuda_runtime.h"
#include "device_launch_parameters.h"
#include <Windows.h>
#include <stdio.h>
#include "shader_code.h"
#include "shader.h"
#include <vector>
#include <glm/glm.hpp>
#include "resource.h"
#include <cuda_gl_interop.h>
#include "quad.h"
#include "kernel.h"

int SCR_WIDTH = 800;
int SCR_HEIGHT = 800;

unsigned int quadVAO, quadVBO, quadEBO;
unsigned int quadTexture;
std::vector<Vertex> vertices;
std::vector<unsigned int> indices;
int indices_count = 0;

glm::vec3 cameraPos(3.f,3.f,4.f);
glm::vec3 lightPos(0.f, 3.f, 0.f);
glm::vec3 lightColor(1.f,1.f,1.f);

void generateQuadBuffers(int rows, int cols, float width, float depth) {
	indices_count = 0;

	glGenVertexArrays(1, &quadVAO);
	glGenBuffers(1, &quadVBO);
	glGenBuffers(1, &quadEBO);

	glBindVertexArray(quadVAO);

	vertices.reserve(rows * cols);
	for (int i = 0; i < rows; i++) {
		for (int j = 0; j < cols; j++) {
			float x = -width / 2.0f + j * (width / (cols - 1));
			float y = 0.0f;
			float z = -depth / 2.0f + i * (depth / (rows - 1));

			float u = (float)j / (cols - 1);
			float v = (float)i / (rows - 1);

			vertices.push_back({
				glm::vec3(x, y, z),
				glm::vec3(0.0f, 1.0f, 0.0f),
				glm::vec2(u, v),
				glm::vec3(x, y, z),
			});
		}
	}

	// Indices
	for (int i = 0; i < rows - 1; i++) {
		for (int j = 0; j < cols - 1; j++) {
			int v0 = i * cols + j;
			int v1 = v0 + 1;
			int v2 = v0 + cols;
			int v3 = v2 + 1;

			indices.push_back(v0);
			indices.push_back(v2);
			indices.push_back(v1);

			indices.push_back(v1);
			indices.push_back(v2);
			indices.push_back(v3);

			indices_count += 6;
		}
	}

	glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(Vertex) * vertices.size(), vertices.data(), GL_DYNAMIC_DRAW); // since we will update those often

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, quadEBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(unsigned int) * indices.size(), indices.data(), GL_STATIC_DRAW);

	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, position));
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, texcoord));
	glEnableVertexAttribArray(2);

	glBindVertexArray(0);
}

void LoadOceanTexture() {
	HRSRC hRes = FindResource(NULL, MAKEINTRESOURCE(IDB_PNG1), "PNG");
	if (!hRes) return;
	HGLOBAL hGlobal = LoadResource(NULL, hRes);
	if (!hGlobal) return;
	const void* imageData = LockResource(hGlobal);
	DWORD image_size = SizeofResource(NULL, hRes);
	if (!imageData || image_size == 0) return;

	int w, h, c;
	unsigned char* pixels = stbi_load_from_memory(
		(const stbi_uc*)imageData,
		image_size, &w, &h, &c, STBI_rgb_alpha
	);
	if (!pixels) return;

	glGenTextures(1, &quadTexture);
	glBindTexture(GL_TEXTURE_2D, quadTexture);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glBindTexture(GL_TEXTURE_2D, 0);
	stbi_image_free(pixels);
}

int main() {
	glfwInit();
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE); // temporary

	GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "CUDA Ocean", NULL, NULL);
	if (!window) {
		MessageBoxA(NULL, "Failed to create window", "Error", MB_OK);
		return -1;
	}

	glfwMakeContextCurrent(window);
	glfwSwapInterval(1);
	if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
		glfwTerminate();
		MessageBoxA(NULL, "Failed to init GL context", "Error", MB_OK);
	}

	Shader shader(quad_vertex_shader, quad_fragment_shader);

	generateQuadBuffers(300, 300, 15.f, 15.f);
	LoadOceanTexture();

	cudaGraphicsResource* cudaVBO;
	cudaGraphicsGLRegisterBuffer(&cudaVBO, quadVBO, cudaGraphicsRegisterFlagsWriteDiscard);

	glm::mat4 projection = glm::perspective(glm::radians(45.0f), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.01f, 100.f);
	glm::mat4 view = glm::lookAt(cameraPos, glm::vec3(0.f, 0.f, 0.f), glm::vec3(0.f, 1.f, 0.f));

	glEnable(GL_DEPTH_TEST);

	const int numVertices = vertices.size();

	while (!glfwWindowShouldClose(window)) {
		glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		Vertex* devPtr;
		size_t numBytes;
		cudaGraphicsMapResources(1, &cudaVBO, 0);
		cudaGraphicsResourceGetMappedPointer((void**)&devPtr, &numBytes, cudaVBO);
		cudaRunWaveKernel(devPtr, numVertices, glfwGetTime(),200,200);
		cudaGraphicsUnmapResources(1, &cudaVBO, 0);

		glBindVertexArray(quadVAO);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, quadTexture);
		shader.use();
		shader.setMat4("model", glm::mat4(1.0f));
		shader.setMat4("view", view);
		shader.setMat4("projection", projection);
		shader.setInt("tex", 0);
		shader.setVec3("lightPos", lightPos);
		shader.setVec3("lightColor", lightColor);
		shader.setVec3("viewPos", cameraPos);
		glDrawElements(GL_TRIANGLES, indices_count, GL_UNSIGNED_INT, 0);
		glBindTexture(GL_TEXTURE_2D, 0);
		glBindVertexArray(0);

		glfwPollEvents();
		glfwSwapBuffers(window);
	}

	glfwTerminate();
	return 0;
}