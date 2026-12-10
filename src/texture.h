#pragma once
#include <string>
#include <vector>
#include <glad/glad.h>
#include <iostream>
#include "stb_image.h"
using namespace std;

class Texture {
public:
	int width = 0;
	int height = 0;
	int channels = 0;
	unsigned int ID = 0;

	Texture() = default;
	Texture(string path, int off);
	~Texture();
	Texture(const Texture&) = delete;
	Texture& operator=(const Texture&) = delete;
	Texture(Texture&& other) noexcept;
	Texture& operator=(Texture&& other) noexcept;
};

class TextureArray {
public:
	int width = 0;
	int height = 0;
	int channels = 0;
	int layers = 0;
	unsigned int ID = 0;

	TextureArray() = default;
	TextureArray(string prefix, string suffix, vector<string> paths);
	~TextureArray();
	TextureArray(const TextureArray&) = delete;
	TextureArray& operator=(const TextureArray&) = delete;
	TextureArray(TextureArray&& other) noexcept;
	TextureArray& operator=(TextureArray&& other) noexcept;
};
