#ifndef FARFIELD_PADDED_H
#define FARFIELD_PADDED_H

#include <array>
#include <unordered_map>

#include "Chunk.h"
#include "ChunkPos.h"
#include "Constants.h"
#include "Material.h"

using ChunkMap = std::unordered_map<ChunkPos, Chunk, ChunkPosHash>;

struct Padded
{
    static constexpr int CS = Constants::Chunk::SIZE;
    static constexpr int PS = Constants::Chunk::PAD_SIZE;

    std::array<Material, Constants::Chunk::PAD_VOLUME> blocks{};

    // Get Material at (x, y, z) coordinates
    [[nodiscard]] Material& at(const int x, const int y, const int z) noexcept
    {
        return this->blocks[((y + 1) * PS + (z + 1)) * PS + (x + 1)];
    }

    // Get Material at (x, y, z) coordinates
    [[nodiscard]] const Material& at(const int x, const int y, const int z) const noexcept
    {
        return this->blocks[((y + 1) * PS + (z + 1)) * PS + (x + 1)];
    }
};

inline const ChunkData* chunkDataOf(const ChunkMap& chunkMap, const ChunkPos& p) noexcept
{
    const auto it = chunkMap.find(p);

    // Chunk doesn't exist
    if (it == chunkMap.end())
        return nullptr;
    // Chunk is not generated yet
    if (!hasTerrainComplete(it->second.state))
        return nullptr;
    return &it->second.data;
}

inline void extractPadded(const ChunkMap& chunkMap, const ChunkPos& cp, Padded& out)
{
    constexpr int CS = Constants::Chunk::SIZE;
    const Material air = Material::pack(0, 0);

    for (int dy = -1; dy <= 1; ++dy) {
        for (int dz = -1; dz <= 1; ++dz) {
            for (int dx = -1; dx <= 1; ++dx) {
                const ChunkData* c = chunkDataOf(chunkMap, cp.offset(dx, dy, dz));

                const int d[3] = {dx, dy, dz};
                int lo[3]{}, hi[3]{}, src[3]{};

                for (int a = 0; a < 3; ++a) {
                    if (d[a] == -1) {
                        lo[a] = -1;
                        hi[a] = -1;
                        src[a] = CS - 1;
                    }
                    else if (d[a] ==  0) {
                        lo[a] = 0;
                        hi[a] = CS - 1;
                        src[a] = 0;
                    }
                    else {
                        lo[a] = CS;
                        hi[a] = CS;
                        src[a] = 0;
                    }
                }

                if (!c) {
                    for (int y = lo[1]; y <= hi[1]; ++y)
                        for (int z = lo[2]; z <= hi[2]; ++z)
                            for (int x = lo[0]; x <= hi[0]; ++x)
                                out.at(x, y, z) = air;
                    continue;
                }

                if (c->uniform) {
                    for (int y = lo[1]; y <= hi[1]; ++y)
                        for (int z = lo[2]; z <= hi[2]; ++z)
                            for (int x = lo[0]; x <= hi[0]; ++x)
                                out.at(x, y, z) = c->id;
                    continue;
                }

                for (int y = lo[1]; y <= hi[1]; ++y) {
                    for (int z = lo[2]; z <= hi[2]; ++z) {
                        for (int x = lo[0]; x <= hi[0]; ++x) {
                            out.at(x, y, z) = c->at(
                                src[0] + (x - lo[0]),
                                src[1] + (y - lo[1]),
                                src[2] + (z - lo[2])
                            );
                        }
                    }
                }
            }
        }
    }
}

#endif
