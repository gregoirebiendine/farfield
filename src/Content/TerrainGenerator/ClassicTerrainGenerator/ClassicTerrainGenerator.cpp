#include "ClassicTerrainGenerator.h"

ClassicTerrainGenerator::ClassicTerrainGenerator(const BlockRegistry& _blockRegistry, const PrefabRegistry& _prefabRegistry, const uint64_t playerSeed) :
    ATerrainGenerator(_blockRegistry, _prefabRegistry, playerSeed),
    layers({
        {0, this->materials.bedrock},
    }, {
        {0, this->materials.grass},
        {1, this->materials.dirt},
        {DIRT_THICKNESS, this->materials.stone},
    })
{}

ChunkData ClassicTerrainGenerator::generate(const ChunkPos &cp) const
{
    const HeightMap heightMap = computeHeightMap(cp.x, cp.z);
    const int y0 = cp.y * CS;

    ChunkData chunkData = this->generateTerrain(cp, heightMap, y0);
    if (y0 <= heightMap.max + Constants::Generation::TREE_MAX_H && y0 + CS - 1 >= heightMap.min)
        this->generateDecoration(cp, chunkData);

    chunkData.compact();
    return chunkData;
}


ChunkData ClassicTerrainGenerator::generateTerrain(const ChunkPos& cp, const HeightMap& heightMap, const int y0) const
{
    ChunkData chunk;

    // Chunk is under Y=0
    if (y0 < 0) {
        return chunk;
    }

    // Chunk is fully in the air (= above heightmap)
    if (y0 > heightMap.max) {
        return chunk;
    }

    chunk.uniform = false;
    chunk.blocks.assign(Constants::Chunk::VOLUME, this->materials.air);
    for (auto ly = 0; ly < CS; ly++) {
        for (auto lz = 0; lz < CS; lz++) {
            for (auto lx = 0; lx < CS; lx++) {
                const int h = heightMap.h[lz * CS + lx];
                const int wy = y0 + ly;
                Material currentMaterial = this->materials.air;

                if (wy <= h)
                    currentMaterial = this->layers.get(wy, h);
                chunk.blocks[ChunkPos::localCoordsToIndex(lx, ly, lz)] = currentMaterial;
            }
        }
    }
    return chunk;
}

HeightMap ClassicTerrainGenerator::computeHeightMap(const int cx, const int cz) const
{
    HeightMap heightMap;

    heightMap.min = std::numeric_limits<int>::max();
    heightMap.max = std::numeric_limits<int>::min();
    for (auto lz = 0; lz < CS; lz++) {
        for (auto lx = 0; lx < CS; lx++) {
            const auto h = TerrainNoise::groundHeight(this->seeds, cx * CS + lx, cz * CS + lz);
            heightMap.h[lz * CS + lx] = h;
            heightMap.min = std::min(heightMap.min, h);
            heightMap.max = std::max(heightMap.max, h);
        }
    }
    return heightMap;
}
