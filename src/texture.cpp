#include "texture.h"
#include <vector>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

Texture::Texture(string path, int /*off*/) {
	unsigned char* data = stbi_load(path.c_str(), &width, &height, &channels, 0);
	if (!data) cout << "Failed to load texture: " << path << "\n";
	glGenTextures(1, &ID);
	glBindTexture(GL_TEXTURE_2D, ID);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0,
		GL_RGB, GL_UNSIGNED_BYTE, data);
	glGenerateMipmap(GL_TEXTURE_2D);

	stbi_image_free(data);
}

TextureArray::TextureArray(string prefix, string suffix, vector<string> paths) {
	glGenTextures(1, &ID);
	glBindTexture(GL_TEXTURE_2D_ARRAY, ID);

	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_NEAREST);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

	width = 16;
	height = 16;
	layers = 512;
	glTexImage3D(
		GL_TEXTURE_2D_ARRAY,
		0,
		GL_RGB,
		width,
		height,
		layers,
		0,
		GL_RGB,
		GL_UNSIGNED_BYTE,
		nullptr
	);

	for (size_t i = 0; i < paths.size(); i++) {
		string path = prefix + paths[i] + suffix;
		unsigned char* data = stbi_load(path.c_str(), &width, &height, &channels, 0);
		if (channels == 1 && data) {
			unsigned char* nData = static_cast<unsigned char*>(malloc(sizeof(unsigned char) * width * height * 3));
			for (int j = 0; j < width * height; j++) {
				unsigned char c = data[j];
				glm::vec3 cFilter = glm::vec3(0.4f, 0.9f, 0.4f);
				nData[3 * j] = static_cast<unsigned char>(c * cFilter.x);
				nData[3 * j + 1] = static_cast<unsigned char>(c * cFilter.y);
				nData[3 * j + 2] = static_cast<unsigned char>(c * cFilter.z);
			}
			stbi_image_free(data);
			data = nData;
		}
		if (!data) {
			cout << "Failed to load texture: " << path << "\n";
			continue;
		}
		glTexSubImage3D(
			GL_TEXTURE_2D_ARRAY,
			0,
			0, 0, static_cast<GLint>(i),
			width, height, 1,
			GL_RGB,
			GL_UNSIGNED_BYTE,
			data
		);
		stbi_image_free(data);
	}
	glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
	glBindTexture(GL_TEXTURE_2D_ARRAY, 0);
}
