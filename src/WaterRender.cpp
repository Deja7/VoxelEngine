#include "WaterRender.h"
#include <utility>

WaterRender::WaterRender() {
	glGenBuffers(1, &VBO);
	glGenBuffers(1, &EBO);
	glGenVertexArrays(1, &VAO);

	glBindVertexArray(VAO);
	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);

	glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(indices.size() * sizeof(unsigned int)), indices.data(), GL_STATIC_DRAW);
	glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(float)), vertices.data(), GL_STATIC_DRAW);

	GLsizei stride = 3 * sizeof(float);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, nullptr);
	glEnableVertexAttribArray(0);
	glBindVertexArray(0);
}

WaterRender::~WaterRender() {
	if (VAO != 0) glDeleteVertexArrays(1, &VAO);
	if (VBO != 0) glDeleteBuffers(1, &VBO);
	if (EBO != 0) glDeleteBuffers(1, &EBO);
}

WaterRender::WaterRender(WaterRender&& other) noexcept
	: vertices(std::move(other.vertices)), indices(std::move(other.indices)),
	  VBO(other.VBO), VAO(other.VAO), EBO(other.EBO) {
	other.VBO = 0;
	other.VAO = 0;
	other.EBO = 0;
}

WaterRender& WaterRender::operator=(WaterRender&& other) noexcept {
	if (this != &other) {
		if (VAO != 0) glDeleteVertexArrays(1, &VAO);
		if (VBO != 0) glDeleteBuffers(1, &VBO);
		if (EBO != 0) glDeleteBuffers(1, &EBO);
		vertices = std::move(other.vertices);
		indices = std::move(other.indices);
		VBO = other.VBO;
		VAO = other.VAO;
		EBO = other.EBO;
		other.VBO = 0;
		other.VAO = 0;
		other.EBO = 0;
	}
	return *this;
}

void WaterRender::draw() const {
	glBindVertexArray(VAO);
	glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);
	glBindVertexArray(0);
}
