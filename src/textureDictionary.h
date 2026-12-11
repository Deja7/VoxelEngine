#pragma once
#include <string>
#include <unordered_map>
#include <vector>

class TextureDictionary {
public:
	std::vector<std::string> names;
	std::unordered_map<std::string, unsigned int> ids;
	std::vector<std::vector<int>> faces;

	void loadnames();
	void loadfaces();
	int getTextureID(int block, int dir) const;
};
