#pragma once
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "chunk.h"

inline int absmod(int a, int b) {
	if (a >= 0) return a % b;
	return (b - ((-a) % b)) % b;
}

class Camera {
public:
	glm::vec3 pos;
	glm::vec3 front;
	glm::vec3 up;
	float vertical;
	float horizontal;
	glm::ivec3 hoverGlobalPos = glm::ivec3(0, 0, 0);
	glm::ivec3 hoverLocalPos = glm::ivec3(0, 0, 0);
	glm::ivec3 placeGlobalPos = glm::ivec3(0, 0, 0);
	glm::ivec3 placeLocalPos = glm::ivec3(0, 0, 0);
	bool hasHit = false;
	bool hasPlace = false;

	Camera();
	glm::mat4 getViewMatrix();

	void updateLookAtBlock(World& world) {
		glm::vec3 cpos = pos;
		glm::vec3 step = front / 20.f;
		glm::ivec3 prevGlobal(0, 0, 0);
		glm::ivec3 prevLocal(0, 0, 0);
		bool hasPrev = false;

		hasHit = false;
		hasPlace = false;

		for (int i = 0; i < 100; i++) {
			cpos += step;
			glm::ivec3 tmp(
				static_cast<int>(floor(cpos.x)),
				static_cast<int>(floor(cpos.y)),
				static_cast<int>(floor(cpos.z))
			);
			glm::ivec3 tglobal(
				static_cast<int>(floor(tmp.x / 16.f)),
				static_cast<int>(floor(tmp.y / 16.f)),
				static_cast<int>(floor(tmp.z / 16.f))
			);
			glm::ivec3 tlocal(absmod(tmp.x, 16), absmod(tmp.y, 16), absmod(tmp.z, 16));

			if (world.wData.getHashAt(tglobal) == posHash(tglobal)) {
				const Chunk& chunk = world.wData.getAt(tglobal);
				if (chunk.data[static_cast<size_t>(tlocal.y * 256 + tlocal.x * 16 + tlocal.z)] != 0) {
					hoverGlobalPos = tglobal;
					hoverLocalPos = tlocal;
					hasHit = true;
					if (hasPrev && (prevGlobal != tglobal || prevLocal != tlocal)) {
						placeGlobalPos = prevGlobal;
						placeLocalPos = prevLocal;
						hasPlace = true;
					}
					return;
				}
			}

			prevGlobal = tglobal;
			prevLocal = tlocal;
			hasPrev = true;
		}
	}
};
