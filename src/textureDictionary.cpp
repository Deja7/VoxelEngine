#include "textureDictionary.h"
#include <fstream>
#include <iostream>
#include <utility>

void TextureDictionary::loadnames() {
	std::ifstream file("assets/loadlist.txt");
	if (!file.is_open()) {
		std::cerr << "Failed to open assets/loadlist.txt\n";
		return;
	}
	std::string tmp;
	while (file >> tmp) {
		names.push_back(tmp);
		ids[tmp] = static_cast<unsigned int>(names.size() - 1);
	}
}

void TextureDictionary::loadfaces() {
	std::ifstream file("assets/faces.txt");
	if (!file.is_open()) {
		std::cerr << "Failed to open assets/faces.txt\n";
		return;
	}
	std::string tmp;
	while (file >> tmp) {
		if (tmp == "#") {
			if (file >> tmp) {
				int id = static_cast<int>(ids[tmp]);
				faces.push_back({ id, id, id, id, id, id });
			}
		}
		else {
			std::vector<int> faceIds(6, 0);
			faceIds[0] = static_cast<int>(ids[tmp]);
			bool ok = true;
			for (int i = 1; i <= 5; i++) {
				if (!(file >> tmp)) {
					ok = false;
					break;
				}
				faceIds[static_cast<size_t>(i)] = static_cast<int>(ids[tmp]);
			}
			if (ok) {
				faces.push_back(std::move(faceIds));
			}
		}
	}
}

int TextureDictionary::getTextureID(int block, int dir) const {
	if (block <= 0 || block > static_cast<int>(faces.size()) || dir < 0 || dir >= 6) {
		return 0;
	}
	return faces[static_cast<size_t>(block - 1)][static_cast<size_t>(dir)];
}
