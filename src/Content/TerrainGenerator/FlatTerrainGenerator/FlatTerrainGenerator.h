#ifndef FARFIELD_FLATTERRAINGENERATOR_H
#define FARFIELD_FLATTERRAINGENERATOR_H

#include "ATerrainGenerator.h"

class FlatTerrainGenerator : public ATerrainGenerator
{
    // Flat generation specifics
    // HeightMap heightMap;
    int flatLevel;

    [[nodiscard]] ChunkData generateTerrain(const ChunkPos &cp) const;

    protected:
        [[nodiscard]] int getStaticGroundHeight(int wx, int wz) const noexcept override;

    public:
        explicit FlatTerrainGenerator(const BlockRegistry& _blockRegistry, const PrefabRegistry& _prefabRegistry, uint64_t playerSeed);
        [[nodiscard]] ChunkData generate(const ChunkPos &cp) const override;
};

#endif
