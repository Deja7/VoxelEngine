#pragma once
#include <vector>
#include <glad/glad.h>

class WaterRender {
public:
	std::vector<float> vertices = {
		-1.f, 0.f, -1.f,
		1.f, 0.f, -1.f,
		1.f, 0.f, 1.f,
		-1.f, 0.f, 1.f
	};
	std::vector<unsigned int> indices = {
		0, 3, 2,
		0, 2, 1
	};
	unsigned int VBO = 0;
	unsigned int VAO = 0;
	unsigned int EBO = 0;

	WaterRender();
	~WaterRender();
	WaterRender(const WaterRender&) = delete;
	WaterRender& operator=(const WaterRender&) = delete;
	WaterRender(WaterRender&& other) noexcept;
	WaterRender& operator=(WaterRender&& other) noexcept;

	void draw() const;
};
