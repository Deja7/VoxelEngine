#pragma once
#include <glm/glm.hpp>

class World;

int absmod(int a, int b);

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
	void updateFront();
	glm::mat4 getViewMatrix() const;
	void updateLookAtBlock(World& world);
};
