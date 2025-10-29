#include "shader.h"
#include <iostream>

Shader::Shader(const char* vSource, const char* fSource) {
    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);

    glShaderSource(vertexShader, 1, &vSource, NULL);
    glShaderSource(fragmentShader, 1, &fSource, NULL);

    glCompileShader(vertexShader);
    // Check vertex shader
    {
        int success;
        char infoLog[1024];
        glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
        if (!success) {
            glGetShaderInfoLog(vertexShader, 1024, NULL, infoLog);
            std::cerr << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
        }
    }

    glCompileShader(fragmentShader);
    // Check fragment shader
    {
        int success;
        char infoLog[1024];
        glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
        if (!success) {
            glGetShaderInfoLog(fragmentShader, 1024, NULL, infoLog);
            std::cerr << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
        }
    }

    ID = glCreateProgram();
    glAttachShader(ID, vertexShader);
    glAttachShader(ID, fragmentShader);
    glLinkProgram(ID);
    // Check linking
    {
        int success;
        char infoLog[1024];
        glGetProgramiv(ID, GL_LINK_STATUS, &success);
        if (!success) {
            glGetProgramInfoLog(ID, 1024, NULL, infoLog);
            std::cerr << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
        }
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
}

void Shader::use() {
	glUseProgram(ID);
}

void Shader::setMat4(const char* name, const glm::mat4& value) {
	unsigned int uniform = glGetUniformLocation(ID, name);
	glUniformMatrix4fv(uniform, 1, GL_FALSE, glm::value_ptr(value));
}

void Shader::setVec3(const char* name, const glm::vec3& value) {
	unsigned int uniform = glGetUniformLocation(ID, name);
	glUniform3fv(uniform, 1, glm::value_ptr(value));

}

void Shader::setInt(const char* name, const int& value) {
	unsigned int uniform = glGetUniformLocation(ID, name);
	glUniform1i(uniform, value);
}

void Shader::setVec4(const char* name, const glm::vec4& value) {
	unsigned int uniform = glGetUniformLocation(ID, name);
	glUniform4fv(uniform, 1, glm::value_ptr(value));
}