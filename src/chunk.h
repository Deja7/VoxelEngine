#pragma once
#include <queue>
#include <vector>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include "smartmap.h"
#include "textureDictionary.h"

constexpr int MINY = -8;
constexpr int MAXY = 8;
constexpr int MAXV = 2048;

class RenderChunk {
public:
	glm::vec3 offset = glm::vec3(0.0f);
	std::vector<unsigned int> faceData;
	int gpuSlot = -1;
	GLsizei faceCount = 0;
	bool ready = false;
};

class Chunk {
	static constexpr int bpc() { return 4096; }
	static constexpr int bpl() { return 256; }
	static constexpr int bps() { return 16; }
	static constexpr int bsc() { return 1; }

	void itoxyz(int i, int& x, int& y, int& z) const;
	unsigned int getAt(int x, int y, int z) const;
	void insert(int x, int y, int z, int dir, int texture, RenderChunk& render, int sX, int sY) const;

public:
	std::vector<unsigned char> data;
	short LOD = 0;
	short lodL = 1;
	short lodV = 1;

	Chunk() = default;
	explicit Chunk(int lod);

	void init(int lod);
	void genBall(unsigned char block, float r);
	void genChunk(int cX, int cY, int cZ);
	void mesh2(const TextureDictionary& texDict, RenderChunk& render, Chunk* adjacent[6]) const;
};

class World {
private:
	static constexpr int INITIAL_GPU_SLOTS = 2048;
	int maxSlots = INITIAL_GPU_SLOTS;
	std::vector<int> freeSlots;

	void growVBO(int newMaxSlots);
	int allocateSlot();
	void freeSlot(int slot);
	void releaseGL();

public:
	std::queue<glm::ivec3> qGen;
	int radius = 32;
	SmartMap<Chunk> wData;
	SmartMap<RenderChunk> wRender;
	unsigned int wVBO = 0;
	unsigned int wfVBO = 0;
	unsigned int wVAO = 0;
	glm::ivec3 prevPos = glm::ivec3(0, 0, 0);
	int VOLUME = 0;
	int lodL = 1;
	int lodV = 1;

	World();
	~World();
	World(const World&) = delete;
	World& operator=(const World&) = delete;
	World(World&& other) noexcept;
	World& operator=(World&& other) noexcept;

	bool isInRange(const glm::ivec3& a, const glm::ivec3& b) const;
	Chunk* getCondition(glm::ivec3 pos);
	void lazyGen(glm::ivec3 pos, const TextureDictionary& texDict);
	void manageThreads(const TextureDictionary& texDict, int LODS);
	RenderChunk& getRenderAt(glm::ivec3 pos);
	void updateBlock(glm::ivec3 globalPos, glm::ivec3 localPos, int blockID, const TextureDictionary& texDict);
};
