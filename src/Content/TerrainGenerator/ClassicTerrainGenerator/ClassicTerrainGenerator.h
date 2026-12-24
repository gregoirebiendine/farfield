#ifndef FARFIELD_CLASSICTERRAINGENERATOR_H
#define FARFIELD_CLASSICTERRAINGENERATOR_H

#include "ITerrainGenerator.h"

class ClassicTerrainGenerator : protected ITerrainGenerator
{
    protected:
        [[nodiscard]] ChunkData generateTerrain(const ChunkPos &cp) const override;
        [[nodiscard]] HeightMap computeHeightMap(int cx, int cz) const override;

    public:
        explicit ClassicTerrainGenerator(const BlockRegistry& _blockRegistry, const PrefabRegistry& _prefabRegistry, uint64_t playerSeed);
        [[nodiscard]] ChunkData generate(const ChunkPos& cp) const override;
};

#endif
