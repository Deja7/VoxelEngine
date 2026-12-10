#pragma once
#include <climits>
#include <vector>
#include <glm/glm.hpp>

inline constexpr unsigned int SMARTMAP_QUEUED_HASH = 0u;
inline constexpr unsigned int SMARTMAP_EMPTY_HASH = UINT_MAX;

inline unsigned int posHash(glm::ivec3 pos) {
	unsigned int hash = 0;
	hash ^= static_cast<unsigned int>(pos.x) * 73856093u;
	hash ^= static_cast<unsigned int>(pos.y) * 19349663u;
	hash ^= static_cast<unsigned int>(pos.z) * 83492791u;

	hash ^= (hash >> 13);
	hash *= 0x5bd1e995u;
	hash ^= (hash >> 15);

	if (hash == SMARTMAP_QUEUED_HASH || hash == SMARTMAP_EMPTY_HASH) {
		hash = 1u;
	}
	return hash;
}

template <typename T>
class SmartMap {
private:
	std::vector<T> data;
	std::vector<unsigned int> hashes;
	int volume = 0;
	int radius = 32;
	int miny = -8;
	int maxy = 8;
	int lim = 2 * radius;
	int limy = maxy - miny;

	void limit(glm::ivec3& vec) const {
		if (vec.x < 0) vec.x = (lim - ((-vec.x) % lim)) % lim;
		else if (vec.x > 0) vec.x = vec.x % lim;

		if (vec.y < 0) vec.y = (limy - ((-vec.y) % limy)) % limy;
		else if (vec.y > 0) vec.y = vec.y % limy;

		if (vec.z < 0) vec.z = (lim - ((-vec.z) % lim)) % lim;
		else if (vec.z > 0) vec.z = vec.z % lim;
	}

public:
	void init(unsigned int isize) {
		volume = static_cast<int>(isize);
		data.assign(isize, T());
		hashes.assign(isize, SMARTMAP_EMPTY_HASH);
	}

	int getI(glm::ivec3 pos) const {
		pos += glm::ivec3(radius, -miny, radius);
		limit(pos);
		return pos.x + pos.z * (radius * 2) + pos.y * (radius * 2) * (radius * 2);
	}

	T& getAt(glm::ivec3 pos) {
		return data[static_cast<size_t>(getI(pos))];
	}

	const T& getAt(glm::ivec3 pos) const {
		return data[static_cast<size_t>(getI(pos))];
	}

	T& operator[](int i) {
		return data[static_cast<size_t>(i)];
	}

	unsigned int& getHashAt(glm::ivec3 pos) {
		return hashes[static_cast<size_t>(getI(pos))];
	}

	unsigned int getHashAt(glm::ivec3 pos) const {
		return hashes[static_cast<size_t>(getI(pos))];
	}

	void updateHash(glm::ivec3 pos) {
		hashes[static_cast<size_t>(getI(pos))] = posHash(pos);
	}

	int size() const {
		return volume;
	}
};
