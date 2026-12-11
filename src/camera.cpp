#include "camera.h"
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>
#include "chunk.h"

int absmod(int a, int b) {
	if (a >= 0) return a % b;
	return (b - ((-a) % b)) % b;
}

Camera::Camera() {
	up = glm::vec3(0.0f, 1.0f, 0.0f);
	pos = glm::vec3(0.0f, 0.0f, 0.0f);
	front = glm::vec3(1.0f, 0.0f, 0.0f);
	vertical = 0.0f;
	horizontal = 0.0f;
}

void Camera::updateFront() {
	front = glm::normalize(glm::vec3(
		std::cos(glm::radians(horizontal)) * std::cos(glm::radians(vertical)),
		std::sin(glm::radians(vertical)),
		std::sin(glm::radians(horizontal)) * std::cos(glm::radians(vertical))
	));
}

glm::mat4 Camera::getViewMatrix() const {
	return glm::lookAt(pos, pos + front, up);
}

void Camera::updateLookAtBlock(World& world) {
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
			static_cast<int>(std::floor(cpos.x)),
			static_cast<int>(std::floor(cpos.y)),
			static_cast<int>(std::floor(cpos.z))
		);
		glm::ivec3 tglobal(
			static_cast<int>(std::floor(tmp.x / 16.f)),
			static_cast<int>(std::floor(tmp.y / 16.f)),
			static_cast<int>(std::floor(tmp.z / 16.f))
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
