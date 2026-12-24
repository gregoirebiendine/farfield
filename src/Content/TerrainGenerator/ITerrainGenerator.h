#ifndef FARFIELD_ITERRAINGENERATOR_H
#define FARFIELD_ITERRAINGENERATOR_H

#include "ATerrainGenerator.h"

class ITerrainGenerator : protected ATerrainGenerator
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

        // Internal functions
        void generateDecoration(const ChunkPos &cp, ChunkData &chunkData) const override;
        [[nodiscard]] int getStaticGroundHeight(int wx, int wz) const noexcept override;
        bool hasTreeInCell(int cellX, int cellZ, int &outTx, int &outTz) const noexcept override;
        void stampPrefab(ChunkData &chunkData, const ChunkPos &cp, int tx, int ty, int tz, const PrefabMeta &prefab) const override;
        void stampBlock(ChunkData &chunkData, const ChunkPos &cp, int wx, int wy, int wz, Material mat) const override;
        [[nodiscard]] virtual ChunkData generateTerrain(const ChunkPos &cp) const;

    public:
        explicit ITerrainGenerator(const BlockRegistry& _blockRegistry, const PrefabRegistry& _prefabRegistry, uint64_t playerSeed);
};

#endif
