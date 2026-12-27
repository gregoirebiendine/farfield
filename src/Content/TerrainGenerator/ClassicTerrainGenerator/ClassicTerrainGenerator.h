#ifndef FARFIELD_CLASSICTERRAINGENERATOR_H
#define FARFIELD_CLASSICTERRAINGENERATOR_H

#include "ATerrainGenerator.h"

class ClassicTerrainGenerator : public ATerrainGenerator
{
    [[nodiscard]] ChunkData generateTerrain(const ChunkPos &cp) const;
    [[nodiscard]] HeightMap computeHeightMap(int cx, int cz) const;

    public:
        explicit ClassicTerrainGenerator(const BlockRegistry& _blockRegistry, const PrefabRegistry& _prefabRegistry, uint64_t playerSeed);
        [[nodiscard]] ChunkData generate(const ChunkPos& cp) const override;
};

#endif
