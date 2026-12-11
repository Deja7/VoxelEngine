#include "input.h"
#include <glm/glm.hpp>
#include "camera.h"

void Input::onKey(GLFWwindow* window, int key, int action) {
	if (action != GLFW_PRESS) {
		return;
	}

	if (key == GLFW_KEY_ESCAPE) {
		glfwSetWindowShouldClose(window, true);
	}
	else if (key == GLFW_KEY_G) {
		selectedBlock++;
		if (selectedBlock > 8) {
			selectedBlock -= 8;
		}
	}
	else if (key == GLFW_KEY_M) {
		cursorLocked = !cursorLocked;
		glfwSetInputMode(window, GLFW_CURSOR, cursorLocked ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
		if (cursorLocked) {
			firstMouse = true;
		}
	}
	else if (key == GLFW_KEY_P) {
		wireframe = !wireframe;
	}
}

void Input::onMouseMove(double xpos, double ypos, Camera& camera) {
	if (!cursorLocked) {
		return;
	}

	float xf = static_cast<float>(xpos);
	float yf = static_cast<float>(ypos);
	if (firstMouse) {
		lastX = xf;
		lastY = yf;
		firstMouse = false;
	}

	float xoffset = xf - lastX;
	float yoffset = lastY - yf;
	lastX = xf;
	lastY = yf;

	float sensitivity = 0.5f;
	camera.horizontal += xoffset * sensitivity;
	camera.vertical += yoffset * sensitivity;

	if (camera.vertical > 89.0f) {
		camera.vertical = 89.0f;
	}
	if (camera.vertical < -89.0f) {
		camera.vertical = -89.0f;
	}
}

void Input::onMouseButton(int button, int action) {
	if (action != GLFW_PRESS) {
		return;
	}
	if (button == GLFW_MOUSE_BUTTON_RIGHT) {
		rightClick = true;
	}
	if (button == GLFW_MOUSE_BUTTON_LEFT) {
		leftClick = true;
	}
}

void Input::processMovement(GLFWwindow* window, Camera& camera, float delta) const {
	float cameraSpeed = 4.0f * delta;
	if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS) {
		cameraSpeed = 20.0f * delta;
	}

	if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
		camera.pos += cameraSpeed * camera.front;
	if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
		camera.pos -= cameraSpeed * camera.front;
	if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
		camera.pos -= glm::normalize(glm::cross(camera.front, camera.up)) * cameraSpeed;
	if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
		camera.pos += glm::normalize(glm::cross(camera.front, camera.up)) * cameraSpeed;
	if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
		camera.pos += cameraSpeed * camera.up;
	if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
		camera.pos -= cameraSpeed * camera.up;
}

bool Input::consumeLeftClick() {
	bool clicked = leftClick;
	leftClick = false;
	return clicked;
}

bool Input::consumeRightClick() {
	bool clicked = rightClick;
	rightClick = false;
	return clicked;
}

int Input::getSelectedBlock() const {
	return selectedBlock;
}

bool Input::isWireframe() const {
	return wireframe;
}
