#pragma once
#include <glad/glad.h>
#include <Windows.h>
#define GLM_FORCE_PACKED
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
class Shader {
public:
	unsigned int ID;
	Shader(const char* vSource, const char* fSource);
	void use();
	void setMat4(const char* name, const glm::mat4& value);
	void setVec3(const char* name, const glm::vec3& value);
	void setInt(const char* name, const int& value);
	void setVec4(const char* name, const glm::vec4& value);
};