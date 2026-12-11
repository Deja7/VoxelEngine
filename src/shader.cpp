#include "shader.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <utility>
#include <vector>
#include <glm/gtc/type_ptr.hpp>

namespace {
	constexpr const char* SHADER_DIR = "shaders/";
}

Shader::Shader(const std::string& vertexPath, const std::string& fragmentPath) {
	std::ifstream vFile(SHADER_DIR + vertexPath);
	if (!vFile.is_open()) {
		std::cerr << "Failed to open vertex shader: " << SHADER_DIR + vertexPath << "\n";
		return;
	}
	std::stringstream vStream;
	vStream << vFile.rdbuf();
	std::string vCode = vStream.str();
	const char* vcCode = vCode.c_str();

	std::ifstream fFile(SHADER_DIR + fragmentPath);
	if (!fFile.is_open()) {
		std::cerr << "Failed to open fragment shader: " << SHADER_DIR + fragmentPath << "\n";
		return;
	}
	std::stringstream fStream;
	fStream << fFile.rdbuf();
	std::string fCode = fStream.str();
	const char* fcCode = fCode.c_str();

	unsigned int vertex = glCreateShader(GL_VERTEX_SHADER);
	glShaderSource(vertex, 1, &vcCode, nullptr);
	glCompileShader(vertex);
	int success = 0;
	glGetShaderiv(vertex, GL_COMPILE_STATUS, &success);
	if (!success) {
		GLint logLength = 0;
		glGetShaderiv(vertex, GL_INFO_LOG_LENGTH, &logLength);
		std::vector<GLchar> log(static_cast<size_t>(logLength > 0 ? logLength : 1), '\0');
		if (logLength > 0) glGetShaderInfoLog(vertex, logLength, nullptr, log.data());
		std::cerr << "Vertex shader compilation error (" << vertexPath << "):\n" << log.data() << "\n";
	}

	unsigned int fragment = glCreateShader(GL_FRAGMENT_SHADER);
	glShaderSource(fragment, 1, &fcCode, nullptr);
	glCompileShader(fragment);
	glGetShaderiv(fragment, GL_COMPILE_STATUS, &success);
	if (!success) {
		GLint logLength = 0;
		glGetShaderiv(fragment, GL_INFO_LOG_LENGTH, &logLength);
		std::vector<GLchar> log(static_cast<size_t>(logLength > 0 ? logLength : 1), '\0');
		if (logLength > 0) glGetShaderInfoLog(fragment, logLength, nullptr, log.data());
		std::cerr << "Fragment shader compilation error (" << fragmentPath << "):\n" << log.data() << "\n";
	}

	ID = glCreateProgram();
	glAttachShader(ID, vertex);
	glAttachShader(ID, fragment);
	glLinkProgram(ID);

	glGetProgramiv(ID, GL_LINK_STATUS, &success);
	if (!success) {
		GLint logLength = 0;
		glGetProgramiv(ID, GL_INFO_LOG_LENGTH, &logLength);
		std::vector<GLchar> log(static_cast<size_t>(logLength > 0 ? logLength : 1), '\0');
		if (logLength > 0) glGetProgramInfoLog(ID, logLength, nullptr, log.data());
		std::cerr << "Shader program linking error:\n" << log.data() << "\n";
	}

	glDeleteShader(vertex);
	glDeleteShader(fragment);
}

Shader::~Shader() {
	if (ID != 0) {
		glDeleteProgram(ID);
	}
}

Shader::Shader(Shader&& other) noexcept
	: uniformCache(std::move(other.uniformCache)), ID(other.ID) {
	other.ID = 0;
}

Shader& Shader::operator=(Shader&& other) noexcept {
	if (this != &other) {
		if (ID != 0) {
			glDeleteProgram(ID);
		}
		uniformCache = std::move(other.uniformCache);
		ID = other.ID;
		other.ID = 0;
	}
	return *this;
}

GLint Shader::getUniformLocation(const std::string& name) const {
	auto it = uniformCache.find(name);
	if (it != uniformCache.end()) {
		return it->second;
	}
	GLint location = glGetUniformLocation(ID, name.c_str());
	uniformCache.emplace(name, location);
	return location;
}

void Shader::use() const {
	glUseProgram(ID);
}

void Shader::setBool(const std::string& name, bool value) const {
	glUniform1i(getUniformLocation(name), static_cast<int>(value));
}

void Shader::setInt(const std::string& name, int value) const {
	glUniform1i(getUniformLocation(name), value);
}

void Shader::setFloat(const std::string& name, float value) const {
	glUniform1f(getUniformLocation(name), value);
}

void Shader::setMat4(const std::string& name, const glm::mat4& value) const {
	glUniformMatrix4fv(getUniformLocation(name), 1, GL_FALSE, glm::value_ptr(value));
}

void Shader::setVec3(const std::string& name, const glm::vec3& value) const {
	glUniform3fv(getUniformLocation(name), 1, glm::value_ptr(value));
}
