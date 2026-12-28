#ifndef FARFIELD_CLASSICTERRAINGENERATOR_H
#define FARFIELD_CLASSICTERRAINGENERATOR_H

#include "ATerrainGenerator.h"
#include "TerrainLayers.h"

class ClassicTerrainGenerator : public ATerrainGenerator
{
    TerrainLayers layers;

    [[nodiscard]] ChunkData generateTerrain(const ChunkPos &cp, const HeightMap& heightMap, int y0) const;
    [[nodiscard]] HeightMap computeHeightMap(int cx, int cz) const;

    public:
        explicit ClassicTerrainGenerator(const BlockRegistry& _blockRegistry, const PrefabRegistry& _prefabRegistry, uint64_t playerSeed);
        [[nodiscard]] ChunkData generate(const ChunkPos& cp) const override;
};

#endif
