#pragma once
#include <memory>
#include <vector>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "camera.h"
#include "chunk.h"
#include "input.h"
#include "renderer.h"
#include "textureDictionary.h"

class Application {
private:
	static constexpr int LODS = 4;

	GLFWwindow* window = nullptr;
	int windowWidth = 1920;
	int windowHeight = 1080;
	float fov = 80.0f;

	Camera camera;
	Input input;
	TextureDictionary texDict;
	std::unique_ptr<Renderer> renderer;
	std::vector<World> worlds;

	static void framebufferSizeCallback(GLFWwindow* window, int width, int height);
	static void cursorPosCallback(GLFWwindow* window, double xpos, double ypos);
	static void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
	static void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);

	bool initWindow();

public:
	Application() = default;
	~Application();
	Application(const Application&) = delete;
	Application& operator=(const Application&) = delete;

	int run();
};
