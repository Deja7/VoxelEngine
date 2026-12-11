#pragma once
#include <string>
#include <vector>
#include <glad/glad.h>

class Texture {
public:
	int width = 0;
	int height = 0;
	int channels = 0;
	unsigned int ID = 0;

	Texture() = default;
	Texture(const std::string& path, int off);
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
	TextureArray(const std::string& prefix, const std::string& suffix, const std::vector<std::string>& paths);
	~TextureArray();
	TextureArray(const TextureArray&) = delete;
	TextureArray& operator=(const TextureArray&) = delete;
	TextureArray(TextureArray&& other) noexcept;
	TextureArray& operator=(TextureArray&& other) noexcept;
};
