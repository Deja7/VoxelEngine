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
	float deltaS() { return delta; }
	float deltaMS() { return delta * 0.001f; }
	float getElapsed() { return static_cast<float>(glfwGetTime()) - prev; }
};