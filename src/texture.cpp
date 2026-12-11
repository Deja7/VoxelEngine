#include "texture.h"
#include <algorithm>
#include <iostream>
#include "stb_image.h"

Texture::Texture(const std::string& path, int) {
	unsigned char* data = stbi_load(path.c_str(), &width, &height, &channels, 4);
	if (!data) {
		std::cerr << "Failed to load texture: " << path << "\n";
		return;
	}
	glGenTextures(1, &ID);
	glBindTexture(GL_TEXTURE_2D, ID);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0,
		GL_RGBA, GL_UNSIGNED_BYTE, data);
	glGenerateMipmap(GL_TEXTURE_2D);
	glBindTexture(GL_TEXTURE_2D, 0);

	stbi_image_free(data);
}

Texture::~Texture() {
	if (ID != 0) {
		glDeleteTextures(1, &ID);
	}
}

Texture::Texture(Texture&& other) noexcept
	: width(other.width), height(other.height), channels(other.channels), ID(other.ID) {
	other.ID = 0;
	other.width = 0;
	other.height = 0;
	other.channels = 0;
}

Texture& Texture::operator=(Texture&& other) noexcept {
	if (this != &other) {
		if (ID != 0) {
			glDeleteTextures(1, &ID);
		}
		width = other.width;
		height = other.height;
		channels = other.channels;
		ID = other.ID;
		other.ID = 0;
		other.width = 0;
		other.height = 0;
		other.channels = 0;
	}
	return *this;
}

TextureArray::TextureArray(const std::string& prefix, const std::string& suffix, const std::vector<std::string>& paths) {
	width = 16;
	height = 16;
	channels = 4;
	layers = std::max(1, static_cast<int>(paths.size()));

	glGenTextures(1, &ID);
	glBindTexture(GL_TEXTURE_2D_ARRAY, ID);

	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_NEAREST);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

	glTexImage3D(
		GL_TEXTURE_2D_ARRAY,
		0,
		GL_RGBA8,
		width,
		height,
		layers,
		0,
		GL_RGBA,
		GL_UNSIGNED_BYTE,
		nullptr
	);

	for (size_t i = 0; i < paths.size(); i++) {
		std::string path = prefix + paths[i] + suffix;
		int imgW = 0;
		int imgH = 0;
		int imgChannels = 0;
		unsigned char* data = stbi_load(path.c_str(), &imgW, &imgH, &imgChannels, 4);
		if (!data) {
			std::cerr << "Failed to load texture: " << path << "\n";
			continue;
		}
		if (imgW != width || imgH != height) {
			std::cerr << "Texture size mismatch (" << imgW << "x" << imgH << "): " << path << "\n";
			stbi_image_free(data);
			continue;
		}
		glTexSubImage3D(
			GL_TEXTURE_2D_ARRAY,
			0,
			0, 0, static_cast<GLint>(i),
			width, height, 1,
			GL_RGBA,
			GL_UNSIGNED_BYTE,
			data
		);
		stbi_image_free(data);
	}
	glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
	glBindTexture(GL_TEXTURE_2D_ARRAY, 0);
}

TextureArray::~TextureArray() {
	if (ID != 0) {
		glDeleteTextures(1, &ID);
	}
}

TextureArray::TextureArray(TextureArray&& other) noexcept
	: width(other.width), height(other.height), channels(other.channels), layers(other.layers), ID(other.ID) {
	other.ID = 0;
	other.width = 0;
	other.height = 0;
	other.channels = 0;
	other.layers = 0;
}

TextureArray& TextureArray::operator=(TextureArray&& other) noexcept {
	if (this != &other) {
		if (ID != 0) {
			glDeleteTextures(1, &ID);
		}
		width = other.width;
		height = other.height;
		channels = other.channels;
		layers = other.layers;
		ID = other.ID;
		other.ID = 0;
		other.width = 0;
		other.height = 0;
		other.channels = 0;
		other.layers = 0;
	}
	return *this;
}
