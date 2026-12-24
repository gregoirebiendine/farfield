#ifndef FARFIELD_FLATTERRAINGENERATOR_H
#define FARFIELD_FLATTERRAINGENERATOR_H

#include "ITerrainGenerator.h"

class FlatTerrainGenerator : protected ITerrainGenerator
{
    // Flat generation specifics
    HeightMap heightMap;
    int flatLevel;

    protected:
        [[nodiscard]] ChunkData generateTerrain(const ChunkPos &cp) const override;
        [[nodiscard]] int getStaticGroundHeight(int wx, int wz) const noexcept override;

    public:
        explicit FlatTerrainGenerator(const BlockRegistry& _blockRegistry, const PrefabRegistry& _prefabRegistry, uint64_t playerSeed, int yLevel);
        [[nodiscard]] ChunkData generate(const ChunkPos &cp) const override;
};

#endif
