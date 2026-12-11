#include "application.h"
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include "stb_image.h"
#include "timer.h"

Application::~Application() {
	worlds.clear();
	renderer.reset();
	if (window != nullptr) {
		glfwDestroyWindow(window);
		window = nullptr;
	}
	glfwTerminate();
}

void Application::framebufferSizeCallback(GLFWwindow* win, int width, int height) {
	auto* app = static_cast<Application*>(glfwGetWindowUserPointer(win));
	if (app != nullptr) {
		app->windowWidth = width;
		app->windowHeight = height;
	}
	if (width > 0 && height > 0) {
		glViewport(0, 0, width, height);
	}
}

void Application::cursorPosCallback(GLFWwindow* win, double xpos, double ypos) {
	auto* app = static_cast<Application*>(glfwGetWindowUserPointer(win));
	if (app != nullptr) {
		app->input.onMouseMove(xpos, ypos, app->camera);
	}
}

void Application::mouseButtonCallback(GLFWwindow* win, int button, int action, int) {
	auto* app = static_cast<Application*>(glfwGetWindowUserPointer(win));
	if (app != nullptr) {
		app->input.onMouseButton(button, action);
	}
}

void Application::keyCallback(GLFWwindow* win, int key, int, int action, int) {
	auto* app = static_cast<Application*>(glfwGetWindowUserPointer(win));
	if (app != nullptr) {
		app->input.onKey(win, key, action);
	}
}

bool Application::initWindow() {
	if (!glfwInit()) {
		std::cerr << "Failed to initialize GLFW\n";
		return false;
	}

	glfwWindowHint(GLFW_SAMPLES, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	window = glfwCreateWindow(windowWidth, windowHeight, "VoxelEngine", nullptr, nullptr);
	if (window == nullptr) {
		std::cerr << "Failed to create GLFW window\n";
		return false;
	}

	glfwMakeContextCurrent(window);

	if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
		std::cerr << "Failed to initialize GLAD\n";
		return false;
	}

	glfwGetFramebufferSize(window, &windowWidth, &windowHeight);
	if (windowWidth > 0 && windowHeight > 0) {
		glViewport(0, 0, windowWidth, windowHeight);
	}

	glfwSetWindowUserPointer(window, this);
	glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
	glfwSetCursorPosCallback(window, cursorPosCallback);
	glfwSetMouseButtonCallback(window, mouseButtonCallback);
	glfwSetKeyCallback(window, keyCallback);
	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

	return true;
}

int Application::run() {
	std::srand(static_cast<unsigned int>(std::time(nullptr)));
	stbi_set_flip_vertically_on_load(true);

	if (!initWindow()) {
		return -1;
	}

	texDict.loadnames();
	texDict.loadfaces();

	renderer = std::make_unique<Renderer>(texDict);

	worlds.reserve(LODS);
	for (int i = 0; i < LODS; i++) {
		worlds.emplace_back();
		worlds.back().lodL = i + 1;
		worlds.back().lodV = 1 << i;
	}

	Timer timer;
	Timer tickTimer;
	int fps = 0;
	float dayTime = 3.14159265f / 2.0f;

	while (!glfwWindowShouldClose(window)) {
		timer.use();

		if (windowWidth <= 0 || windowHeight <= 0) {
			glfwPollEvents();
			continue;
		}

		dayTime += timer.deltaS() / 10.0f;
		glm::vec3 sun = glm::normalize(glm::vec3(std::cos(dayTime), std::sin(dayTime), 0.0f));
		float aspect = static_cast<float>(windowWidth) / static_cast<float>(windowHeight);
		float timeSeconds = static_cast<float>(glfwGetTime());

		fps++;

		camera.updateFront();
		camera.updateLookAtBlock(worlds[0]);
		renderer->renderFrame(camera, worlds, texDict, sun, aspect, fov, timeSeconds, input.isWireframe());

		if (input.consumeLeftClick() && camera.hasHit) {
			worlds[0].updateBlock(camera.hoverGlobalPos, camera.hoverLocalPos, 0, texDict);
		}

		if (input.consumeRightClick() && camera.hasHit && camera.hasPlace) {
			int blockID = input.getSelectedBlock();
			std::cout << blockID << "\n";
			worlds[0].updateBlock(camera.placeGlobalPos, camera.placeLocalPos, blockID, texDict);
		}

		input.processMovement(window, camera, timer.deltaS());
		glfwSwapBuffers(window);
		glfwPollEvents();

		if (tickTimer.getElapsed() > 1.0f) {
			tickTimer.use();
			std::cout << "fps: " << fps << "\n";
			fps = 0;
			std::cout << camera.pos.x << " " << camera.pos.y << " " << camera.pos.z << "\n";
		}
	}

	return 0;
}
