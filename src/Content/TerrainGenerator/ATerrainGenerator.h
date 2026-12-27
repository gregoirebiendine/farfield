#ifndef FARFIELD_ATERRAINGENERATOR_H
#define FARFIELD_ATERRAINGENERATOR_H

#include <iostream>

#include "ITerrainGenerator.h"
#include "BlockRegistry.h"
#include "PrefabRegistry.h"
#include "Chunk.h"
#include "ChunkData.h"
#include "Noise.h"
#include "Maths.h"

constexpr auto CS = Constants::Chunk::SIZE;
constexpr auto TREE_R = Constants::Generation::TREE_MAX_R;
constexpr auto TREE_H = Constants::Generation::TREE_MAX_H;
constexpr auto TREE_CELL = Constants::Generation::TREE_CELL;
constexpr auto DT = Constants::Generation::DIRT_LAYER_THICKNESS;

struct HeightMap {
    std::array<int, Constants::Chunk::AREA> h{};
    int min = 0;
    int max = 0;

    HeightMap() = default;

    explicit HeightMap(const int y)
    {
        h.fill(64);
        min = y;
        max = y;
    }
};

class ATerrainGenerator : public ITerrainGenerator
{
    protected:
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

        // Generics
        [[nodiscard]] virtual int getStaticGroundHeight(int wx, int wz) const noexcept;
        [[nodiscard]] virtual bool hasTreeInCell(int cellX, int cellZ, int& outTx, int& outTz) const noexcept;
        virtual void generateDecoration(const ChunkPos& cp, ChunkData& chunkData) const;
        virtual void stampPrefab(ChunkData& chunkData, const ChunkPos& cp, int tx, int ty, int tz, const PrefabMeta& prefab) const;
        virtual void stampBlock(ChunkData& chunkData, const ChunkPos& cp, int wx, int wy, int wz, Material mat) const;

    public:
        ATerrainGenerator() = delete;
        ATerrainGenerator(const BlockRegistry& _blockRegistry, const PrefabRegistry& _prefabRegistry, uint64_t playerSeed);
};

#endif
