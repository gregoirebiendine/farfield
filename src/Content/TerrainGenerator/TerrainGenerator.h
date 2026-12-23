#ifndef FARFIELD_TERRAINGENERATOR_H
#define FARFIELD_TERRAINGENERATOR_H

#include <iostream>

#include "BlockRegistry.h"
#include "PrefabRegistry.h"
#include "Chunk.h"
#include "ChunkData.h"
#include "Noise.h"
#include "Maths.h"

struct HeightMap {
    std::array<int, Constants::Chunk::AREA> h{};
    int min = 0;
    int max = 0;
};

class TerrainGenerator
{
    // Registries
    const BlockRegistry& blockRegistry;
    const PrefabRegistry& prefabRegistry;

    // World Seed
    WorldSeeds seeds;

    // Material cache
    const Material stone;
    const Material dirt;
    const Material grass;
    const Material air;
    const Material oakLeaves;

    // Prefab cache
    PrefabId oakTree1;

    // Internal generation function
    [[nodiscard]] HeightMap computeHeightMap(int cx, int cz) const;
    [[nodiscard]] bool hasTreeInCell(int cellX, int cellZ, int& outTx, int& outTz) const noexcept;
    [[nodiscard]] ChunkData generateTerrain(const ChunkPos& cp) const;
    void generateDecoration(const ChunkPos& cp, ChunkData& chunkData) const;
    void stampPrefab(ChunkData& chunkData, const ChunkPos& cp, int tx, int ty, int tz, const PrefabMeta& prefab) const;
    void stampBlock(ChunkData& chunkData, const ChunkPos& cp, int wx, int wy, int wz, Material mat) const;

    // Map type generation
    [[nodiscard]] ChunkData generateFlatWorld(const ChunkPos& cp) const;

    public:
        explicit TerrainGenerator(const BlockRegistry& _blockRegistry, const PrefabRegistry& _prefabRegistry, uint64_t playerSeed);
        [[nodiscard]] ChunkData generate(const ChunkPos& cp) const;
};

#endif
