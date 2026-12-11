#pragma once
#include <GLFW/glfw3.h>

class Camera;

class Input {
private:
	float lastX = 400.0f;
	float lastY = 300.0f;
	bool firstMouse = true;
	bool leftClick = false;
	bool rightClick = false;
	bool cursorLocked = true;
	bool wireframe = false;
	int selectedBlock = 1;

public:
	void onKey(GLFWwindow* window, int key, int action);
	void onMouseMove(double xpos, double ypos, Camera& camera);
	void onMouseButton(int button, int action);
	void processMovement(GLFWwindow* window, Camera& camera, float delta) const;

	bool consumeLeftClick();
	bool consumeRightClick();
	int getSelectedBlock() const;
	bool isWireframe() const;
};
