#include "ClassicTerrainGenerator.h"

ClassicTerrainGenerator::ClassicTerrainGenerator(const BlockRegistry& _blockRegistry, const PrefabRegistry& _prefabRegistry, const uint64_t playerSeed) :
    ITerrainGenerator(_blockRegistry, _prefabRegistry, playerSeed)
{}

ChunkData ClassicTerrainGenerator::generate(const ChunkPos &cp) const
{
    const HeightMap heightMap = computeHeightMap(cp.x, cp.z);
    const int y0 = cp.y * CS;
    ChunkData chunkData = this->generateTerrain(cp);

    if (y0 <= heightMap.max + Constants::Generation::TREE_MAX_H && y0 + CS - 1 >= heightMap.min)
        this->generateDecoration(cp, chunkData);

    chunkData.compact();
    return chunkData;
}


ChunkData ClassicTerrainGenerator::generateTerrain(const ChunkPos& cp) const
{
    constexpr auto DT = Constants::Generation::DIRT_LAYER_THICKNESS;
    const HeightMap heightMap = this->computeHeightMap(cp.x, cp.z);
    const int y0 = cp.y * CS;
    ChunkData chunk;

    // Chunk is under Y=0
    if (cp.y * CS < 0) {
        return chunk;
    }

    // Chunk is fully in the air (= above heightmap)
    if (y0 > heightMap.max) {
        return chunk;
    }

    // Chunk is under dirt layer (= full stone)
    if (y0 + CS - 1 < heightMap.min - DT) {
        chunk.id = this->stone;
        return chunk;
    }

    chunk.uniform = false;
    chunk.blocks.assign(Constants::Chunk::VOLUME, this->air);
    for (auto ly = 0; ly < CS; ly++) {
        for (auto lz = 0; lz < CS; lz++) {
            for (auto lx = 0; lx < CS; lx++) {
                const auto h = heightMap.h[lz * CS + lx];
                const auto wy = y0 + ly;
                Material currentMaterial = this->air;

                if (wy <= h - DT)
                    currentMaterial = this->stone;
                else if (wy > h - DT && wy < h)
                    currentMaterial = this->dirt;
                else if (wy == h)
                    currentMaterial = this->grass;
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
