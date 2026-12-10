#pragma once
#include <time.h>
#include <vector>
#include <unordered_map>
#include <bitset>
#include <string>
#include <iostream>
#include <fstream>
#include <cstdlib>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <queue>
#include <thread>
#include "textureDictionary.h"
#include "Perlin.h"
#include "timer.h"
#include "smartmap.h"
#define MINY -8
#define MAXY 8
//#define MAXV 12288
#define MAXV 12288 / 8
using namespace std;

class RenderChunk {
public:
	glm::vec3 offset;
	vector<unsigned int>faceData;
	bool ready;
	RenderChunk() {
		ready = false;
	}
};

class Chunk{
	static constexpr int bpc() { return 4096; } // blocks per chunk
	static constexpr int bpl() { return 256; }  // blocks per layer
	static constexpr int bps() { return 16; }   // blocks per slice
	static constexpr int bsc() { return 1; }    // block scale

	void itoxyz(int i, int& x, int& y, int& z) {
		y = i / bpl();
		x = (i % bpl()) / bps();
		z = i % bps();
	}

	unsigned int getAt(int x, int y, int z) {
		if (x >= 0 && x < bps() && y >= 0 && y < bps() && z >= 0 && z < bps()) return data[y * bpl() + x * bps() + z];
		return 0;
	}
	void insert(int x, int y, int z, int dir, int texture, RenderChunk& render, int sX, int sY) {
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
	short lodL = 1, lodV = 1;
	Chunk() {}
	Chunk(int lod) {
		LOD = static_cast<short>(lod);
		if (LOD > 4) LOD = 4;
		else if (LOD < 0) LOD = 0;

		data.resize(bpc(), 0);
	}
	void init(int lod) {
		LOD = static_cast<short>(lod);
		if (LOD > 4) LOD = 4;
		else if (LOD < 0) LOD = 0;
		data.resize(bpc());
	}

	void genBall(unsigned char block, float r) {
		for (int i = 0; i < 4096; i++) {
			int x, y, z;
			itoxyz(i, x, y, z);

			float dx = static_cast<float>(x) - 7.5f;
			float dy = static_cast<float>(y) - 7.5f;
			float dz = static_cast<float>(z) - 7.5f;
			float dist = sqrtf(dx * dx + dy * dy + dz * dz);

			if (dist < r && y >= 8) data[i] = block;
			else data[i] = 0;
		}
	}

	void genChunk(int cX, int cY, int cZ) {
		// Generate procedural terrain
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
						if (Y > 27) data[I] = 2;
						else data[I] = 4;
					}
					else if (fabsf(static_cast<float>(Y) - pVal) <= 3.0f * lodV) data[I] = 1;
					else data[I] = 3;
				}
				else data[I] = 0;
			}
		}

		// Load persisted chunk edits if present
		string filename = "test/" + to_string(cX) + '$' + to_string(cY) + '$' + to_string(cZ) + ".chunk";
		fstream file;
		file.open("worlds/" + filename);
		if (!file.is_open()) return;

		while (!file.eof()) {
			int readI = 0, readV = 0;
			file >> readI >> readV;
			cout << readI << " " << readV << "\n";
			data[readI] = static_cast<unsigned char>(readV);
		}

		file.close();
	}

	void mesh2(TextureDictionary& texDict, RenderChunk& render, Chunk* adjacent[6]) {
		int layers[6][16][256];
		render.faceData.clear();
		//cout<<render.faceData.size()<<"&\n";
		//X+
		for (int L = 0; L < bps(); L++) {
			for (int i = 0; i < bpl(); i++) {
				int z = i % bps(), y = i / bps();
				if (!getAt(L + 1, y, z)) layers[1][L][i] = getAt(L, y, z);
				else layers[1][L][i] = 0;
				if (L == 15 && (adjacent[1] == nullptr || adjacent[1]->getAt(0, y, z))) layers[1][L][i] = 0;
			}
		}

		//Y+
		for (int L = 0; L < bps(); L++) {
			for (int i = 0; i < bpl(); i++) {
				int x = i % bps(), z = i / bps();
				if (!getAt(x, L+1, z)) layers[5][L][i] = getAt(x, L, z);
				else layers[5][L][i] = 0;
				if (L == 15 && (adjacent[5] == nullptr || adjacent[5]->getAt(x, 0, z))) layers[5][L][i] = 0;
			}
		}

		//Z+
		for (int L = 0; L < bps(); L++) {
			for (int i = 0; i < bpl(); i++) {
				int x = i % bps(), y = i / bps();
				if (!getAt(x, y, L + 1)) layers[2][L][i] = getAt(x, y, L);
				else layers[2][L][i] = 0;
				if (L == 15 && (adjacent[2] == nullptr || adjacent[2]->getAt(x, y, 0))) layers[2][L][i] = 0;
			}
		}

		//X-
		for (int L = 0; L < bps(); L++) {
			for (int i = 0; i < bpl(); i++) {
				int z = i % bps(), y = i / bps();
				if (!getAt(L - 1, y, z)) layers[3][L][i] = getAt(L, y, z);
				else layers[3][L][i] = 0;
				if (L == 0 && (adjacent[3] == nullptr || adjacent[3]->getAt(15, y, z))) layers[3][L][i] = 0;
			}
		}

		//Y-
		for (int L = 0; L < bps(); L++) {
			for (int i = 0; i < bpl(); i++) {
				int x = i % bps(), z = i / bps();
				if (!getAt(x, L - 1, z)) layers[4][L][i] = getAt(x, L, z);
				else layers[4][L][i] = 0;
				if (L == 0 && (adjacent[4] == nullptr || adjacent[4]->getAt(x, 15, z))) layers[4][L][i] = 0;
			}
		}

		//Z-
		for (int L = 0; L < bps(); L++) {
			for (int i = 0; i < bpl(); i++) {
				int x = i % bps(), y = i / bps();
				if (!getAt(x, y, L - 1)) layers[0][L][i] = getAt(x, y, L);
				else layers[0][L][i] = 0;
				if (L == 0 && (adjacent[0] == nullptr || adjacent[0]->getAt(x, y, 15))) layers[0][L][i] = 0;
			}
		}

		
		for (int D = 0; D < 6; D++) {
			for (int L = 0; L < bps(); L++) {
				vector<bool>vis(bpl(), 0);
				for (int i = 0; i < bpl(); i++) {
					if (vis[i]) continue;
					int ref = layers[D][L][i];
					if (ref == 0) continue;
					int x = i % bps(), y = i / bps();
					int xI = x + 1;

					while (xI < bps() && layers[D][L][i + xI - x] == ref && vis[i + xI - x] == 0) {
						vis[i + xI - x] = 1;
						xI++;
					}

					int yI = y + 1;
					bool fine = 1;
					while (yI < bps() && fine) {
						for (int vx = x; vx < xI; vx++) {
							if (layers[D][L][i + vx - x + bps() * (yI - y)] != ref) fine = 0;
						}

						if (fine) {
							for (int vx = x; vx < xI; vx++) {
								vis[i + vx - x + bps() * (yI - y)] = 1;
							}
							yI++;
						}
					}
					xI--;
					yI--;

					//std::cout << ref << " " << D << "\n";
					ref = texDict.getTextureID(ref, D);

					switch (D) {
					case 0: insert(x + (xI - x), y, L, 0, ref, render, xI - x, yI - y); break;
					case 1: insert(L, y, x + (xI - x), 1, ref, render, xI - x, yI - y); break;
					case 2: insert(x, y, L, 2, ref, render, xI - x, yI - y); break;
					case 3: insert(L, y, x, 3, ref, render, xI - x, yI - y); break;
					case 4: insert(x, L, y, 4, ref, render, xI - x, yI - y); break;
					case 5: insert(x + (xI - x), L, y, 5, ref, render, xI - x, yI - y); break;
					}

				}
			}
		}
	}
};

class World {
	public:
		queue<glm::ivec3>qGen;

		int radius;
		SmartMap<Chunk>wData;
		SmartMap<RenderChunk>wRender;
		unsigned int wVBO, wfVBO, wVAO;
		glm::ivec3 prevPos;
		int VOLUME;
		int lodL;
		int lodV;
		World() {
			radius = 32;
			VOLUME = (radius * 2) * (radius * 2) * (MAXY - MINY);
			cout << "Volume: " << VOLUME << "\n";
			wData.init(static_cast<unsigned int>(VOLUME));
			wRender.init(static_cast<unsigned int>(VOLUME));
			for (int i = 0; i < VOLUME; i++) {
				wData[i].init(0);
			}
			prevPos = glm::ivec3(0, 0, 0);
			lodL = 1;
			lodV = 1;
			glGenBuffers(1, &wVBO);
			glBindBuffer(GL_ARRAY_BUFFER, wVBO);
			glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(MAXV) * VOLUME * sizeof(int), nullptr, GL_STATIC_DRAW);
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
			glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
			glEnableVertexAttribArray(0);
			glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
			glEnableVertexAttribArray(1);

			glEnableVertexAttribArray(2);
			glBindBuffer(GL_ARRAY_BUFFER, wVBO);
			glVertexAttribIPointer(2, 1, GL_UNSIGNED_INT, sizeof(unsigned int), (void*)0);
			glBindBuffer(GL_ARRAY_BUFFER, 0);
			glVertexAttribDivisor(2, 1);
			glBindVertexArray(0);
		}
		~World(){
		}

		bool isInRange(const glm::ivec3& a, const glm::ivec3& b) {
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

		void lazyGen(glm::ivec3 pos, TextureDictionary& texDict) {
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
			wData.getAt(pos).mesh2(texDict, wRender.getAt(pos), pts);
			wRender.getAt(pos).offset = pos;
			wRender.updateHash(pos);

			glBindBuffer(GL_ARRAY_BUFFER, wVBO);
			glBufferSubData(GL_ARRAY_BUFFER, static_cast<GLintptr>(wRender.getI(pos)) * MAXV * sizeof(int),
				static_cast<GLsizeiptr>(wRender.getAt(pos).faceData.size() * sizeof(int)), wRender.getAt(pos).faceData.data());
			glBindBuffer(GL_ARRAY_BUFFER, 0);

			wRender.getAt(pos).ready = true;
		}

		void manageThreads(TextureDictionary& texDict, int LODS) {
			if (qGen.empty()) return;
			Timer timer;
			while (timer.getElapsed() < 0.04f / LODS) {
				if (qGen.empty()) return;
				lazyGen(qGen.front(), texDict);
				qGen.pop();
			}
		}

		RenderChunk& getRenderAt(glm::ivec3 pos, TextureDictionary& /*texDict*/) {
			unsigned int hash = posHash(pos);
			if (hash == wRender.getHashAt(pos)) return wRender.getAt(pos);
			else {
				if (wRender.getHashAt(pos) != 0) {
					qGen.push(pos);
					wRender.getHashAt(pos) = 0;
					wRender.getAt(pos).ready = false;
				}
				return wRender.getAt(pos);
			}
		}

		void updateBlock(glm::ivec3 globalPos, glm::ivec3 localPos, int blockID, TextureDictionary& texDict) {
			wData.getAt(globalPos).data[localPos.y * 256 + localPos.x * 16 + localPos.z] = static_cast<unsigned char>(blockID);

			string filename = "test/" + to_string(globalPos.x) + '$' + to_string(globalPos.y) + '$' + to_string(globalPos.z) + ".chunk";
			fstream file;
			file.open("worlds/" + filename, fstream::app);
			int i = 256 * localPos.y + 16 * localPos.x + localPos.z;
			file << i << " " << blockID << "\n";
			file.close();

			lazyGen(globalPos, texDict);
			if (localPos.x == 0) lazyGen(globalPos + glm::ivec3(-1, 0, 0), texDict);
			else if (localPos.x == 15) lazyGen(globalPos + glm::ivec3(1, 0, 0), texDict);
			if (localPos.y == 0) lazyGen(globalPos + glm::ivec3(0, -1, 0), texDict);
			else if (localPos.y == 15) lazyGen(globalPos + glm::ivec3(0, 1, 0), texDict);
			if (localPos.z == 0) lazyGen(globalPos + glm::ivec3(0, 0, -1), texDict);
			else if (localPos.z == 15) lazyGen(globalPos + glm::ivec3(0, 0, 1), texDict);
		}
};

