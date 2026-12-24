#ifndef FARFIELD_ATERRAINGENERATOR_H
#define FARFIELD_ATERRAINGENERATOR_H

#include <iostream>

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

class ATerrainGenerator
{
    protected:
        // Internal generation function
        [[nodiscard]] virtual HeightMap computeHeightMap(int cx, int cz) const = 0;
        [[nodiscard]] virtual bool hasTreeInCell(int cellX, int cellZ, int& outTx, int& outTz) const noexcept = 0;
        [[nodiscard]] virtual int getStaticGroundHeight(int wx, int wz) const noexcept = 0;
        virtual void generateDecoration(const ChunkPos& cp, ChunkData& chunkData) const = 0;
        virtual void stampPrefab(ChunkData& chunkData, const ChunkPos& cp, int tx, int ty, int tz, const PrefabMeta& prefab) const = 0;
        virtual void stampBlock(ChunkData& chunkData, const ChunkPos& cp, int wx, int wy, int wz, Material mat) const = 0;

        // Map type generation
        [[nodiscard]] virtual ChunkData generateTerrain(const ChunkPos& cp) const = 0;

    public:
        ATerrainGenerator() = delete;
        ATerrainGenerator(const BlockRegistry& _blockRegistry, const PrefabRegistry& _prefabRegistry, uint64_t playerSeed);
        virtual ~ATerrainGenerator() = default;

        [[nodiscard]] virtual ChunkData generate(const ChunkPos& cp) const = 0;
};

#endif
