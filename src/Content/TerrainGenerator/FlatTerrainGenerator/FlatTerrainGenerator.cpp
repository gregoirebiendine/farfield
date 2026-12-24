#include "FlatTerrainGenerator.h"

FlatTerrainGenerator::FlatTerrainGenerator(const BlockRegistry& _blockRegistry, const PrefabRegistry& _prefabRegistry, const uint64_t playerSeed, const int yLevel) :
    ITerrainGenerator(_blockRegistry, _prefabRegistry, playerSeed),
    heightMap(yLevel),
    flatLevel(yLevel)
{}

ChunkData FlatTerrainGenerator::generate(const ChunkPos &cp) const
{
    ChunkData chunkData = this->generateTerrain(cp);
    const int y0 = cp.y * CS;

    if (y0 <= this->heightMap.max + Constants::Generation::TREE_MAX_H && y0 + CS - 1 >= this->heightMap.min)
        this->generateDecoration(cp, chunkData);

    chunkData.compact();
    return chunkData;
}

ChunkData FlatTerrainGenerator::generateTerrain(const ChunkPos &cp) const
{
    ChunkData chunk;
    chunk.uniform = false;
    chunk.blocks.assign(Constants::Chunk::VOLUME, this->air);

    // chunk Y=3
    if (cp.y == this->flatLevel >> 4) {
        for (int z = 0; z < CS; ++z)
            for (int x = 0; x < CS; ++x)
                chunk.set(x, this->flatLevel & 15, z, this->grass);
    }
    return chunk;
}

int FlatTerrainGenerator::getStaticGroundHeight(int wx, int wz) const noexcept
{
    return this->flatLevel;
}
