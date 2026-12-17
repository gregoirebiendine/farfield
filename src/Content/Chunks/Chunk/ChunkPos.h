#ifndef FARFIELD_CHUNKPOS_H
#define FARFIELD_CHUNKPOS_H

#include <cmath>
#include <ostream>
#include <string>
#include <glm/glm.hpp>

#include "Constants.h"
#include "Seed.h"

struct BlockPos
{
    int x, y, z;

    bool operator==(const BlockPos& other) const = default;

    static BlockPos fromWorld(const int wx, const int wy, const int wz)
    {
        return {wx & 15, wy & 15, wz & 15};
    }

    static BlockPos fromWorld(const glm::vec3& pos)
    {
        return {
            static_cast<int>(std::floor(pos.x)) & 15,
            static_cast<int>(std::floor(pos.y)) & 15,
            static_cast<int>(std::floor(pos.z)) & 15
        };
    }
};

struct ChunkPos {
    int x = 0, y = 0, z = 0;

    static ChunkPos fromWorld(const int wx, const int wy, const int wz)
    {
        return {.x = wx >> 4, .y = wy >> 4, .z = wz >> 4};
    }

    static ChunkPos fromWorld(const glm::vec3& pos)
    {
        return {
            .x = static_cast<int>(std::floor(pos.x)) >> 4,
            .y = static_cast<int>(std::floor(pos.y)) >> 4,
            .z = static_cast<int>(std::floor(pos.z)) >> 4
        };
    }

    static BlockPos indexToLocalCoords(const int index)
    {
        return {
            index & 15,
            (index >> 8) & 15,
            (index >> 4) & 15
        };
    }

    static int localCoordsToIndex(const int x, const int y, const int z)
    {
        return (y << 8) | (z << 4) | x;
    }

    [[nodiscard]] ChunkPos offset(const int dx, const int dy, const int dz) const
    {
        return {x + dx, y + dy, z + dz};
    }

    ChunkPos operator*(const int mul) const
    {
        return {.x = x * mul, .y = y * mul, .z = z * mul};
    }

    bool operator<(const ChunkPos& other) const
    {
        if (x != other.x) return x < other.x;
        if (y != other.y) return y < other.y;
        return z < other.z;
    }

    bool operator==(const ChunkPos& other) const = default;
};

inline std::string operator+(const std::string& lhs, const ChunkPos& cp)
{
    return lhs + std::to_string(cp.x) + ", " + std::to_string(cp.y) + ", " + std::to_string(cp.z);
}

struct ChunkPosHash {
    size_t operator()(const ChunkPos& p) const noexcept {
        uint64_t h = RNG::mix64(static_cast<uint64_t>(static_cast<uint32_t>(p.x)) * 0xA0761D6478BD642Full);
        h = RNG::mix64(h ^ (static_cast<uint64_t>(static_cast<uint32_t>(p.y)) * 0xE7037ED1A0B428DBull));
        h = RNG::mix64(h ^ (static_cast<uint64_t>(static_cast<uint32_t>(p.z)) * 0x8EBC6AF09C88C6E3ull));
        return static_cast<size_t>(h);
    }
};

#endif
