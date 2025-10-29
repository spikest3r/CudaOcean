#pragma once
#define GLM_FORCE_PACKED
#include <glm/glm.hpp>
struct Vertex {
	glm::vec3 position;
	glm::vec3 normal;
	glm::vec2 texcoord;
	glm::vec3 ogPosition;
};