#include "shader.h"
#include <vector>

#define DIR "shaders/"

Shader::Shader(string vertexPath, string fragmentPath) {
	string vCode, fCode;
	fstream vFile, fFile;
	stringstream vStream, fStream;

	vFile.open(DIR + vertexPath);
	if (!vFile.is_open()) {
		std::cerr << "Failed to open vertex shader: " << DIR + vertexPath << "\n";
		return;
	}
	vStream << vFile.rdbuf();
	vFile.close();
	vCode = vStream.str();
	const char* vcCode = vCode.c_str();

	fFile.open(DIR + fragmentPath);
	if (!fFile.is_open()) {
		std::cerr << "Failed to open fragment shader: " << DIR + fragmentPath << "\n";
		return;
	}
	fStream << fFile.rdbuf();
	fFile.close();
	fCode = fStream.str();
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

Shader::Shader(Shader&& other) noexcept : ID(other.ID) {
	other.ID = 0;
}

Shader& Shader::operator=(Shader&& other) noexcept {
	if (this != &other) {
		if (ID != 0) {
			glDeleteProgram(ID);
		}
		ID = other.ID;
		other.ID = 0;
	}
	return *this;
}

void Shader::use() {
	glUseProgram(ID);
}

void Shader::setBool(const string& name, bool value) {
	glUniform1i(glGetUniformLocation(ID, name.c_str()), static_cast<int>(value));
}

void Shader::setInt(const string& name, int value) {
	glUniform1i(glGetUniformLocation(ID, name.c_str()), value);
}

void Shader::setFloat(const string& name, float value) {
	glUniform1f(glGetUniformLocation(ID, name.c_str()), value);
}

void Shader::setMat4(const string& name, glm::mat4 value) {
	glUniformMatrix4fv(glGetUniformLocation(ID, name.c_str()), 1, GL_FALSE, glm::value_ptr(value));
}

void Shader::setVec3(const string& name, glm::vec3 value) {
	glUniform3fv(glGetUniformLocation(ID, name.c_str()), 1, glm::value_ptr(value));
}
