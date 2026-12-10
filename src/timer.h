#pragma once
#include <GLFW/glfw3.h>

class Timer {
private:
	float prev;
	float delta;
public:
	Timer() {
		prev = static_cast<float>(glfwGetTime());
		delta = 0.0f;
	}
	void use() {
		float current = static_cast<float>(glfwGetTime());
		delta = current - prev;
		prev = current;
	}
	float deltaS() const { return delta; }
	float deltaMS() const { return delta * 1000.0f; }
	float getElapsed() const { return static_cast<float>(glfwGetTime()) - prev; }
};
