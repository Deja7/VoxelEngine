#include "renderer.h"
#include <cmath>
#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>
#include "camera.h"
#include "chunk.h"
#include "textureDictionary.h"

Renderer::Renderer(const TextureDictionary& texDict)
	: textures("assets/block/", ".png", texDict.names),
	  chunkShader("vertex.glsl", "fragment.glsl"),
	  skyboxShader("screen.glsl", "skybox.glsl"),
	  hoverShader("hoverVertex.glsl", "hoverFragment.glsl"),
	  waterShader("waterVertex.glsl", "waterFragment.glsl") {
	initSkyboxBuffers();
	initHoverBuffers();

	glEnable(GL_DEPTH_TEST);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glEnable(GL_CULL_FACE);
	glEnable(GL_MULTISAMPLE);
}

Renderer::~Renderer() {
	if (hoverVAO != 0) glDeleteVertexArrays(1, &hoverVAO);
	if (hoverVBO != 0) glDeleteBuffers(1, &hoverVBO);
	if (hoverEBO != 0) glDeleteBuffers(1, &hoverEBO);
	if (skyVAO != 0) glDeleteVertexArrays(1, &skyVAO);
	if (skyVBO != 0) glDeleteBuffers(1, &skyVBO);
	if (skyEBO != 0) glDeleteBuffers(1, &skyEBO);
}

void Renderer::initSkyboxBuffers() {
	float screenVertices[] = {
		-1.f, -1.f,
		-1.f,  1.f,
		 1.f,  1.f,
		 1.f, -1.f
	};

	unsigned int screenIndices[] = {
		2, 1, 0,
		3, 2, 0
	};

	glGenBuffers(1, &skyVBO);
	glGenBuffers(1, &skyEBO);
	glGenVertexArrays(1, &skyVAO);

	glBindVertexArray(skyVAO);
	glBindBuffer(GL_ARRAY_BUFFER, skyVBO);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, skyEBO);

	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(screenIndices), screenIndices, GL_STATIC_DRAW);
	glBufferData(GL_ARRAY_BUFFER, sizeof(screenVertices), screenVertices, GL_STATIC_DRAW);

	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);
	glEnableVertexAttribArray(0);
	glBindVertexArray(0);
}

void Renderer::initHoverBuffers() {
	float cubeVertices[] = {
		-0.5f, -0.5f, -0.5f,
		 0.5f, -0.5f, -0.5f,
		 0.5f, -0.5f,  0.5f,
		-0.5f, -0.5f,  0.5f,
		-0.5f,  0.5f, -0.5f,
		 0.5f,  0.5f, -0.5f,
		 0.5f,  0.5f,  0.5f,
		-0.5f,  0.5f,  0.5f
	};

	unsigned int cubeIndices[] = {
		0, 4, 5,
		0, 5, 1,
		1, 5, 6,
		1, 6, 2,
		2, 6, 7,
		2, 7, 3,
		3, 7, 4,
		3, 4, 0,
		0, 2, 3,
		0, 1, 2,
		4, 7, 6,
		4, 6, 5
	};

	glGenBuffers(1, &hoverVBO);
	glGenBuffers(1, &hoverEBO);
	glGenVertexArrays(1, &hoverVAO);

	glBindVertexArray(hoverVAO);
	glBindBuffer(GL_ARRAY_BUFFER, hoverVBO);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, hoverEBO);

	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(cubeIndices), cubeIndices, GL_STATIC_DRAW);
	glBufferData(GL_ARRAY_BUFFER, sizeof(cubeVertices), cubeVertices, GL_STATIC_DRAW);

	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
	glEnableVertexAttribArray(0);
	glBindVertexArray(0);
}

void Renderer::renderFrame(
	const Camera& camera,
	std::vector<World>& worlds,
	const TextureDictionary& texDict,
	const glm::vec3& sun,
	float aspect,
	float fov,
	float timeSeconds,
	bool wireframe
) {
	glm::mat4 model(1.0f);
	glm::mat4 view = camera.getViewMatrix();
	glm::mat4 projection = glm::perspective(glm::radians(fov), aspect, 0.1f, 10000.0f);
	glm::mat4 mvp = projection * view * model;

	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	skyboxShader.use();
	skyboxShader.setVec3("sun", sun);
	skyboxShader.setVec3("front", camera.front);
	skyboxShader.setFloat("aspect", aspect);
	skyboxShader.setFloat("fov", fov);
	glBindVertexArray(skyVAO);
	glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);
	glBindVertexArray(0);
	glClear(GL_DEPTH_BUFFER_BIT);

	glPolygonMode(GL_FRONT_AND_BACK, wireframe ? GL_LINE : GL_FILL);

	chunkShader.use();
	chunkShader.setVec3("sunPos", sun);
	chunkShader.setMat4("model", model);
	chunkShader.setMat4("view", view);
	chunkShader.setMat4("projection", projection);
	chunkShader.setVec3("center", camera.pos);

	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D_ARRAY, textures.ID);
	chunkShader.setInt("textures", 0);

	int lodCount = static_cast<int>(worlds.size());
	glm::ivec3 camChunkBase = glm::ivec3(camera.pos) / 16;

	for (int i = 0; i < lodCount; i++) {
		World& world = worlds[static_cast<size_t>(i)];
		world.manageThreads(texDict, lodCount);
		int lodScale = 1 << i;
		glm::ivec3 camLodChunk = camChunkBase / lodScale;
		glm::ivec3 camLodOffset = camLodChunk * lodScale;

		chunkShader.setInt("slod", lodScale);
		glBindVertexArray(world.wVAO);

		for (int x = -world.radius + 1; x < world.radius - 1; x++) {
			for (int y = MINY + 1; y < MAXY - 1; y++) {
				for (int z = -world.radius + 1; z < world.radius - 1; z++) {
					if (i > 0 && x > -world.radius / 2 && x < world.radius / 2 - 1 &&
						z > -world.radius / 2 && z < world.radius / 2 - 1) {
						continue;
					}
					glm::ivec3 cpos = glm::ivec3(x, y, z) + camLodChunk;
					glm::vec3 chunkPos = glm::vec3(cpos * (lodScale * 16));
					glm::vec4 transformed = mvp * glm::vec4(chunkPos, 1.0f);
					if (transformed.z < -16.0f) continue;

					const RenderChunk& current = world.getRenderAt(cpos);
					if (!current.ready || current.gpuSlot < 0 || current.faceCount == 0) continue;

					glm::ivec3 chpos = glm::ivec3(x, y, z) * lodScale + camLodOffset;
					chunkShader.setVec3("chunkOffset", glm::vec3(chpos));
					glDrawArraysInstancedBaseInstance(
						GL_TRIANGLE_STRIP,
						0,
						4,
						current.faceCount,
						static_cast<GLuint>(MAXV * current.gpuSlot)
					);
				}
			}
		}
	}
	glBindVertexArray(0);

	if (camera.hasHit) {
		hoverShader.use();
		hoverShader.setVec3("globalPos", glm::vec3(camera.hoverGlobalPos));
		hoverShader.setVec3("localPos", glm::vec3(camera.hoverLocalPos));
		hoverShader.setMat4("model", model);
		hoverShader.setMat4("view", view);
		hoverShader.setMat4("projection", projection);
		hoverShader.setFloat("timeK", 1.06f + std::sin(timeSeconds * 4.0f) * 0.02f);

		glBindVertexArray(hoverVAO);
		glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, nullptr);
		glBindVertexArray(0);
	}

	waterShader.use();
	waterShader.setMat4("model", model);
	waterShader.setMat4("view", view);
	waterShader.setMat4("projection", projection);
	waterShader.setFloat("timeK", timeSeconds * 4.0f);
	waterShader.setVec3("sunPos", sun);
	water.draw();
}
