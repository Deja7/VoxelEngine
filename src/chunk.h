#pragma once
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <queue>
#include <string>
#include <vector>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "textureDictionary.h"
#include "Perlin.h"
#include "timer.h"
#include "smartmap.h"

#define MINY -8
#define MAXY 8
#define MAXV 2048

using namespace std;

class RenderChunk {
public:
	glm::vec3 offset = glm::vec3(0.0f);
	vector<unsigned int> faceData;
	int gpuSlot = -1;
	GLsizei faceCount = 0;
	bool ready = false;
};

class Chunk {
	static constexpr int bpc() { return 4096; }
	static constexpr int bpl() { return 256; }
	static constexpr int bps() { return 16; }
	static constexpr int bsc() { return 1; }

	void itoxyz(int i, int& x, int& y, int& z) const {
		y = i / bpl();
		x = (i % bpl()) / bps();
		z = i % bps();
	}

	unsigned int getAt(int x, int y, int z) const {
		if (x >= 0 && x < bps() && y >= 0 && y < bps() && z >= 0 && z < bps()) {
			return data[static_cast<size_t>(y * bpl() + x * bps() + z)];
		}
		return 0;
	}

	void insert(int x, int y, int z, int dir, int texture, RenderChunk& render, int sX, int sY) const {
		sX = (sX + 1) * bsc() - 1;
		sY = (sY + 1) * bsc() - 1;
		x *= bsc();
		y *= bsc();
		z *= bsc();

		unsigned int D = 0;
		D = (D | static_cast<unsigned int>(x)) << 4;
		D = (D | static_cast<unsigned int>(y)) << 4;
		D = (D | static_cast<unsigned int>(z)) << 3;
		D = (D | static_cast<unsigned int>(dir)) << 4;
		D = (D | static_cast<unsigned int>(sX)) << 4;
		D = (D | static_cast<unsigned int>(sY)) << 9;
		D = D | static_cast<unsigned int>(texture);

		render.faceData.push_back(D);
	}

public:
	vector<unsigned char> data;
	short LOD = 0;
	short lodL = 1;
	short lodV = 1;

	Chunk() = default;

	explicit Chunk(int lod) {
		init(lod);
	}

	void init(int lod) {
		LOD = static_cast<short>(std::clamp(lod, 0, 4));
		data.assign(static_cast<size_t>(bpc()), 0);
	}

	void genBall(unsigned char block, float r) {
		for (int i = 0; i < bpc(); i++) {
			int x, y, z;
			itoxyz(i, x, y, z);

			float dx = static_cast<float>(x) - 7.5f;
			float dy = static_cast<float>(y) - 7.5f;
			float dz = static_cast<float>(z) - 7.5f;
			float dist = sqrtf(dx * dx + dy * dy + dz * dz);

			if (dist < r && y >= 8) data[static_cast<size_t>(i)] = block;
			else data[static_cast<size_t>(i)] = 0;
		}
	}

	void genChunk(int cX, int cY, int cZ) {
		Perlin perlin;
		float flatVal = 1000.0f;
		for (int i = 0; i < bpl(); i++) {
			int xi = (i % bpl()) / bps();
			int zi = i % bps();
			float x = static_cast<float>(xi);
			float z = static_cast<float>(zi);
			size_t octaves = 8;
			float pVal = 0.0f;
			float perl = perlin.fractal(octaves, (16 * cX * lodV + bsc() * x * lodV) / flatVal, (16 * cZ * lodV + bsc() * z * lodV) / flatVal);
			if (perl >= 0.0f) pVal = powf(sinf(perl * 3.14f / 2.1f), 3.0f);
			else pVal = sinf(perl) / 1.5f;
			pVal = 2.0f * (pVal + 1.0f) + 1.0f;
			pVal = powf(pVal, 3.0f);
			for (int y = bps() - 1; y >= 0; y--) {
				int I = y * bpl() + xi * bps() + zi;
				int Y = cY * 16 * lodV + y * bsc() * lodV;
				if (Y <= pVal) {
					if (fabsf(static_cast<float>(Y) - pVal) <= 1.0f * bsc() * lodV) {
						if (Y > 27) data[static_cast<size_t>(I)] = 2;
						else data[static_cast<size_t>(I)] = 4;
					}
					else if (fabsf(static_cast<float>(Y) - pVal) <= 3.0f * lodV) data[static_cast<size_t>(I)] = 1;
					else data[static_cast<size_t>(I)] = 3;
				}
				else data[static_cast<size_t>(I)] = 0;
			}
		}

		string filename = "test/" + to_string(cX) + '$' + to_string(cY) + '$' + to_string(cZ) + ".chunk";
		ifstream file("worlds/" + filename);
		if (!file.is_open()) return;

		int readI = 0;
		int readV = 0;
		while (file >> readI >> readV) {
			if (readI >= 0 && readI < bpc() && readV >= 0 && readV <= 255) {
				data[static_cast<size_t>(readI)] = static_cast<unsigned char>(readV);
			}
		}
	}

	void mesh2(const TextureDictionary& texDict, RenderChunk& render, Chunk* adjacent[6]) const {
		int layers[6][16][256];
		render.faceData.clear();

		for (int L = 0; L < bps(); L++) {
			for (int i = 0; i < bpl(); i++) {
				int z = i % bps(), y = i / bps();
				if (!getAt(L + 1, y, z)) layers[1][L][i] = static_cast<int>(getAt(L, y, z));
				else layers[1][L][i] = 0;
				if (L == 15 && (adjacent[1] == nullptr || adjacent[1]->getAt(0, y, z))) layers[1][L][i] = 0;
			}
		}

		for (int L = 0; L < bps(); L++) {
			for (int i = 0; i < bpl(); i++) {
				int x = i % bps(), z = i / bps();
				if (!getAt(x, L + 1, z)) layers[5][L][i] = static_cast<int>(getAt(x, L, z));
				else layers[5][L][i] = 0;
				if (L == 15 && (adjacent[5] == nullptr || adjacent[5]->getAt(x, 0, z))) layers[5][L][i] = 0;
			}
		}

		for (int L = 0; L < bps(); L++) {
			for (int i = 0; i < bpl(); i++) {
				int x = i % bps(), y = i / bps();
				if (!getAt(x, y, L + 1)) layers[2][L][i] = static_cast<int>(getAt(x, y, L));
				else layers[2][L][i] = 0;
				if (L == 15 && (adjacent[2] == nullptr || adjacent[2]->getAt(x, y, 0))) layers[2][L][i] = 0;
			}
		}

		for (int L = 0; L < bps(); L++) {
			for (int i = 0; i < bpl(); i++) {
				int z = i % bps(), y = i / bps();
				if (!getAt(L - 1, y, z)) layers[3][L][i] = static_cast<int>(getAt(L, y, z));
				else layers[3][L][i] = 0;
				if (L == 0 && (adjacent[3] == nullptr || adjacent[3]->getAt(15, y, z))) layers[3][L][i] = 0;
			}
		}

		for (int L = 0; L < bps(); L++) {
			for (int i = 0; i < bpl(); i++) {
				int x = i % bps(), z = i / bps();
				if (!getAt(x, L - 1, z)) layers[4][L][i] = static_cast<int>(getAt(x, L, z));
				else layers[4][L][i] = 0;
				if (L == 0 && (adjacent[4] == nullptr || adjacent[4]->getAt(x, 15, z))) layers[4][L][i] = 0;
			}
		}

		for (int L = 0; L < bps(); L++) {
			for (int i = 0; i < bpl(); i++) {
				int x = i % bps(), y = i / bps();
				if (!getAt(x, y, L - 1)) layers[0][L][i] = static_cast<int>(getAt(x, y, L));
				else layers[0][L][i] = 0;
				if (L == 0 && (adjacent[0] == nullptr || adjacent[0]->getAt(x, y, 15))) layers[0][L][i] = 0;
			}
		}

		for (int D = 0; D < 6; D++) {
			for (int L = 0; L < bps(); L++) {
				vector<bool> vis(static_cast<size_t>(bpl()), false);
				for (int i = 0; i < bpl(); i++) {
					if (vis[static_cast<size_t>(i)]) continue;
					int ref = layers[D][L][i];
					if (ref == 0) continue;
					int x = i % bps(), y = i / bps();
					int xI = x + 1;

					while (xI < bps() && layers[D][L][i + xI - x] == ref && !vis[static_cast<size_t>(i + xI - x)]) {
						vis[static_cast<size_t>(i + xI - x)] = true;
						xI++;
					}

					int yI = y + 1;
					bool fine = true;
					while (yI < bps() && fine) {
						for (int vx = x; vx < xI; vx++) {
							if (layers[D][L][i + vx - x + bps() * (yI - y)] != ref) {
								fine = false;
								break;
							}
						}

						if (fine) {
							for (int vx = x; vx < xI; vx++) {
								vis[static_cast<size_t>(i + vx - x + bps() * (yI - y))] = true;
							}
							yI++;
						}
					}
					xI--;
					yI--;

					int texID = texDict.getTextureID(ref, D);

					switch (D) {
					case 0: insert(x + (xI - x), y, L, 0, texID, render, xI - x, yI - y); break;
					case 1: insert(L, y, x + (xI - x), 1, texID, render, xI - x, yI - y); break;
					case 2: insert(x, y, L, 2, texID, render, xI - x, yI - y); break;
					case 3: insert(L, y, x, 3, texID, render, xI - x, yI - y); break;
					case 4: insert(x, L, y, 4, texID, render, xI - x, yI - y); break;
					case 5: insert(x + (xI - x), L, y, 5, texID, render, xI - x, yI - y); break;
					}
				}
			}
		}
	}
};

class World {
private:
	static constexpr int INITIAL_GPU_SLOTS = 2048;
	int maxSlots = INITIAL_GPU_SLOTS;
	vector<int> freeSlots;

	void growVBO(int newMaxSlots) {
		GLsizeiptr oldSize = static_cast<GLsizeiptr>(MAXV) * maxSlots * static_cast<GLsizeiptr>(sizeof(unsigned int));
		GLsizeiptr newSize = static_cast<GLsizeiptr>(MAXV) * newMaxSlots * static_cast<GLsizeiptr>(sizeof(unsigned int));
		unsigned int newVBO = 0;
		glGenBuffers(1, &newVBO);
		glBindBuffer(GL_COPY_WRITE_BUFFER, newVBO);
		glBufferData(GL_COPY_WRITE_BUFFER, newSize, nullptr, GL_DYNAMIC_DRAW);
		glBindBuffer(GL_COPY_READ_BUFFER, wVBO);
		glCopyBufferSubData(GL_COPY_READ_BUFFER, GL_COPY_WRITE_BUFFER, 0, 0, oldSize);
		glBindBuffer(GL_COPY_READ_BUFFER, 0);
		glBindBuffer(GL_COPY_WRITE_BUFFER, 0);
		glDeleteBuffers(1, &wVBO);
		wVBO = newVBO;

		glBindVertexArray(wVAO);
		glBindBuffer(GL_ARRAY_BUFFER, wVBO);
		glVertexAttribIPointer(2, 1, GL_UNSIGNED_INT, sizeof(unsigned int), nullptr);
		glBindBuffer(GL_ARRAY_BUFFER, 0);
		glBindVertexArray(0);

		freeSlots.reserve(freeSlots.size() + static_cast<size_t>(newMaxSlots - maxSlots));
		for (int s = newMaxSlots - 1; s >= maxSlots; s--) {
			freeSlots.push_back(s);
		}
		maxSlots = newMaxSlots;
	}

	int allocateSlot() {
		if (freeSlots.empty()) {
			growVBO(maxSlots * 2);
		}
		int slot = freeSlots.back();
		freeSlots.pop_back();
		return slot;
	}

	void freeSlot(int slot) {
		if (slot >= 0) {
			freeSlots.push_back(slot);
		}
	}

	void releaseGL() {
		if (wVAO != 0) glDeleteVertexArrays(1, &wVAO);
		if (wVBO != 0) glDeleteBuffers(1, &wVBO);
		if (wfVBO != 0) glDeleteBuffers(1, &wfVBO);
		wVAO = 0;
		wVBO = 0;
		wfVBO = 0;
	}

public:
	queue<glm::ivec3> qGen;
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

	World() {
		radius = 32;
		VOLUME = (radius * 2) * (radius * 2) * (MAXY - MINY);
		wData.init(static_cast<unsigned int>(VOLUME));
		wRender.init(static_cast<unsigned int>(VOLUME));
		for (int i = 0; i < VOLUME; i++) {
			wData[i].init(0);
		}

		freeSlots.reserve(static_cast<size_t>(maxSlots));
		for (int s = maxSlots - 1; s >= 0; s--) {
			freeSlots.push_back(s);
		}

		glGenBuffers(1, &wVBO);
		glBindBuffer(GL_ARRAY_BUFFER, wVBO);
		glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(MAXV) * maxSlots * static_cast<GLsizeiptr>(sizeof(unsigned int)), nullptr, GL_DYNAMIC_DRAW);
		glBindBuffer(GL_ARRAY_BUFFER, 0);

		float faceVertices[] = {
			1.f, 0.f, 0.f, 1.f, 0.f,
			1.f, 0.f, 1.f, 1.f, 1.f,
			0.f, 0.f, 0.f, 0.f, 0.f,
			0.f, 0.f, 1.f, 0.f, 1.f
		};

		glGenVertexArrays(1, &wVAO);
		glGenBuffers(1, &wfVBO);
		glBindVertexArray(wVAO);
		glBindBuffer(GL_ARRAY_BUFFER, wfVBO);
		glBufferData(GL_ARRAY_BUFFER, sizeof(faceVertices), faceVertices, GL_STATIC_DRAW);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), nullptr);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), reinterpret_cast<void*>(3 * sizeof(float)));
		glEnableVertexAttribArray(1);

		glEnableVertexAttribArray(2);
		glBindBuffer(GL_ARRAY_BUFFER, wVBO);
		glVertexAttribIPointer(2, 1, GL_UNSIGNED_INT, sizeof(unsigned int), nullptr);
		glBindBuffer(GL_ARRAY_BUFFER, 0);
		glVertexAttribDivisor(2, 1);
		glBindVertexArray(0);
	}

	~World() {
		releaseGL();
	}

	World(const World&) = delete;
	World& operator=(const World&) = delete;

	World(World&& other) noexcept
		: maxSlots(other.maxSlots),
		  freeSlots(std::move(other.freeSlots)),
		  qGen(std::move(other.qGen)),
		  radius(other.radius),
		  wData(std::move(other.wData)),
		  wRender(std::move(other.wRender)),
		  wVBO(other.wVBO),
		  wfVBO(other.wfVBO),
		  wVAO(other.wVAO),
		  prevPos(other.prevPos),
		  VOLUME(other.VOLUME),
		  lodL(other.lodL),
		  lodV(other.lodV) {
		other.wVBO = 0;
		other.wfVBO = 0;
		other.wVAO = 0;
	}

	World& operator=(World&& other) noexcept {
		if (this != &other) {
			releaseGL();
			maxSlots = other.maxSlots;
			freeSlots = std::move(other.freeSlots);
			qGen = std::move(other.qGen);
			radius = other.radius;
			wData = std::move(other.wData);
			wRender = std::move(other.wRender);
			wVBO = other.wVBO;
			wfVBO = other.wfVBO;
			wVAO = other.wVAO;
			prevPos = other.prevPos;
			VOLUME = other.VOLUME;
			lodL = other.lodL;
			lodV = other.lodV;
			other.wVBO = 0;
			other.wfVBO = 0;
			other.wVAO = 0;
		}
		return *this;
	}

	bool isInRange(const glm::ivec3& a, const glm::ivec3& b) const {
		glm::ivec3 c = a - b;
		return !(abs(c.x) > radius || abs(c.z) > radius || c.y > MAXY || c.y < MINY);
	}

	Chunk* getCondition(glm::ivec3 pos) {
		if (posHash(pos) != wData.getHashAt(pos)) {
			wData.getAt(pos).lodL = static_cast<short>(lodL);
			wData.getAt(pos).lodV = static_cast<short>(lodV);
			wData.getAt(pos).genChunk(pos.x, pos.y, pos.z);
			wData.updateHash(pos);
		}
		return &wData.getAt(pos);
	}

	void lazyGen(glm::ivec3 pos, const TextureDictionary& texDict) {
		Chunk* pts[6];
		unsigned int hash = posHash(pos);
		pts[0] = getCondition(glm::ivec3(pos.x, pos.y, pos.z - 1));
		pts[1] = getCondition(glm::ivec3(pos.x + 1, pos.y, pos.z));
		pts[2] = getCondition(glm::ivec3(pos.x, pos.y, pos.z + 1));
		pts[3] = getCondition(glm::ivec3(pos.x - 1, pos.y, pos.z));
		pts[4] = getCondition(glm::ivec3(pos.x, pos.y - 1, pos.z));
		pts[5] = getCondition(glm::ivec3(pos.x, pos.y + 1, pos.z));
		if (hash != wData.getHashAt(pos)) {
			wData.getAt(pos).lodL = static_cast<short>(lodL);
			wData.getAt(pos).lodV = static_cast<short>(lodV);
			wData.getAt(pos).genChunk(pos.x, pos.y, pos.z);
			wData.updateHash(pos);
		}

		RenderChunk& rc = wRender.getAt(pos);
		wData.getAt(pos).mesh2(texDict, rc, pts);
		rc.offset = pos;
		wRender.updateHash(pos);

		if (rc.faceData.empty()) {
			if (rc.gpuSlot >= 0) {
				freeSlot(rc.gpuSlot);
				rc.gpuSlot = -1;
			}
			rc.faceCount = 0;
		}
		else {
			if (rc.gpuSlot < 0) {
				rc.gpuSlot = allocateSlot();
			}
			size_t uploadCount = std::min(rc.faceData.size(), static_cast<size_t>(MAXV));
			rc.faceCount = static_cast<GLsizei>(uploadCount);

			glBindBuffer(GL_ARRAY_BUFFER, wVBO);
			glBufferSubData(
				GL_ARRAY_BUFFER,
				static_cast<GLintptr>(rc.gpuSlot) * MAXV * static_cast<GLintptr>(sizeof(unsigned int)),
				static_cast<GLsizeiptr>(uploadCount * sizeof(unsigned int)),
				rc.faceData.data()
			);
			glBindBuffer(GL_ARRAY_BUFFER, 0);
		}

		rc.ready = true;
	}

	void manageThreads(const TextureDictionary& texDict, int LODS) {
		if (qGen.empty()) return;
		Timer timer;
		while (timer.getElapsed() < 0.04f / LODS) {
			if (qGen.empty()) return;
			lazyGen(qGen.front(), texDict);
			qGen.pop();
		}
	}

	RenderChunk& getRenderAt(glm::ivec3 pos) {
		unsigned int hash = posHash(pos);
		if (hash == wRender.getHashAt(pos)) return wRender.getAt(pos);
		if (wRender.getHashAt(pos) != SMARTMAP_QUEUED_HASH) {
			qGen.push(pos);
			wRender.getHashAt(pos) = SMARTMAP_QUEUED_HASH;
			wRender.getAt(pos).ready = false;
		}
		return wRender.getAt(pos);
	}

	void updateBlock(glm::ivec3 globalPos, glm::ivec3 localPos, int blockID, const TextureDictionary& texDict) {
		if (localPos.x < 0 || localPos.x >= 16 || localPos.y < 0 || localPos.y >= 16 || localPos.z < 0 || localPos.z >= 16) {
			return;
		}
		Chunk* chunk = getCondition(globalPos);
		int index = localPos.y * 256 + localPos.x * 16 + localPos.z;
		chunk->data[static_cast<size_t>(index)] = static_cast<unsigned char>(blockID);

		std::filesystem::create_directories("worlds/test");
		string filename = "test/" + to_string(globalPos.x) + '$' + to_string(globalPos.y) + '$' + to_string(globalPos.z) + ".chunk";
		ofstream file("worlds/" + filename, ios::app);
		if (file.is_open()) {
			file << index << " " << blockID << "\n";
		}

		lazyGen(globalPos, texDict);
		if (localPos.x == 0) lazyGen(globalPos + glm::ivec3(-1, 0, 0), texDict);
		else if (localPos.x == 15) lazyGen(globalPos + glm::ivec3(1, 0, 0), texDict);
		if (localPos.y == 0) lazyGen(globalPos + glm::ivec3(0, -1, 0), texDict);
		else if (localPos.y == 15) lazyGen(globalPos + glm::ivec3(0, 1, 0), texDict);
		if (localPos.z == 0) lazyGen(globalPos + glm::ivec3(0, 0, -1), texDict);
		else if (localPos.z == 15) lazyGen(globalPos + glm::ivec3(0, 0, 1), texDict);
	}
};
