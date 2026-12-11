#pragma once
#include <vector>
#include <glm/glm.hpp>
#include "shader.h"
#include "texture.h"
#include "WaterRender.h"

class Camera;
class TextureDictionary;
class World;

class Renderer {
private:
	TextureArray textures;
	Shader chunkShader;
	Shader skyboxShader;
	Shader hoverShader;
	Shader waterShader;
	WaterRender water;

	unsigned int skyVAO = 0;
	unsigned int skyVBO = 0;
	unsigned int skyEBO = 0;

	unsigned int hoverVAO = 0;
	unsigned int hoverVBO = 0;
	unsigned int hoverEBO = 0;

	void initSkyboxBuffers();
	void initHoverBuffers();

public:
	explicit Renderer(const TextureDictionary& texDict);
	~Renderer();
	Renderer(const Renderer&) = delete;
	Renderer& operator=(const Renderer&) = delete;

	void renderFrame(
		const Camera& camera,
		std::vector<World>& worlds,
		const TextureDictionary& texDict,
		const glm::vec3& sun,
		float aspect,
		float fov,
		float timeSeconds,
		bool wireframe
	);
};
