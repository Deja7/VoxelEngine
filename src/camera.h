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
	else return (b - ((-a) % b)) % b;
}

class Camera{
public:
	glm::vec3 pos;
	glm::vec3 front;
	glm::vec3 up;
	float vertical;
	float horizontal;
	glm::vec3 hoverGlobalPos = glm::vec3(0.0, 0.0, 0.0);
	glm::vec3 hoverLocalPos = glm::vec3(0.0, 0.0, 0.0);
	glm::vec3 placeGlobalPos = glm::vec3(0.0, 0.0, 0.0);
	glm::vec3 placeLocalPos = glm::vec3(0.0, 0.0, 0.0);
	Camera();
	glm::mat4 getViewMatrix();

	void updateLookAtBlock(World& world) {
		glm::vec3 cpos = pos, step = front / 20.f;
		for (int i = 0; i < 100; i++) {
			cpos += step;
			glm::ivec3 tmp(static_cast<int>(floor(cpos.x)), static_cast<int>(floor(cpos.y)), static_cast<int>(floor(cpos.z)));
			glm::ivec3 tglobal(static_cast<int>(floor(tmp.x / 16.f)), static_cast<int>(floor(tmp.y / 16.f)), static_cast<int>(floor(tmp.z / 16.f)));
			glm::ivec3 tlocal(absmod(tmp.x, 16), absmod(tmp.y, 16), absmod(tmp.z, 16));
			placeGlobalPos = hoverGlobalPos;
			placeLocalPos = hoverLocalPos;
			hoverGlobalPos = tglobal;
			hoverLocalPos = tlocal;
			if (world.wData.getAt(tglobal).data[tlocal.y * 256 + tlocal.x * 16 + tlocal.z] != 0) return;
		}
		hoverGlobalPos = glm::vec3(0, 0, 0);
		hoverLocalPos = glm::vec3(0, 0, 0);
		placeGlobalPos = glm::vec3(0, 0, 0);
		placeLocalPos = glm::vec3(0, 0, 0);
	}
};

