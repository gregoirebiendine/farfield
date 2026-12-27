#include "FlatTerrainGenerator.h"

FlatTerrainGenerator::FlatTerrainGenerator(const BlockRegistry& _blockRegistry, const PrefabRegistry& _prefabRegistry, const uint64_t playerSeed) :
    ATerrainGenerator(_blockRegistry, _prefabRegistry, playerSeed),
    // heightMap(64),
    flatLevel(64)
{}

ChunkData FlatTerrainGenerator::generate(const ChunkPos &cp) const
{
    ChunkData chunkData = this->generateTerrain(cp);
    const int y0 = cp.y * CS;

    // TODO : Should be removed because flat terrain doesn't have trees
    if (y0 <= this->flatLevel + Constants::Generation::TREE_MAX_H && y0 + CS - 1 >= this->flatLevel)
        this->generateDecoration(cp, chunkData);

    chunkData.compact();
    return chunkData;
}

ChunkData FlatTerrainGenerator::generateTerrain(const ChunkPos &cp) const
{
    const int y0 = cp.y * CS;
    ChunkData chunk;

    // Chunk is under Y=0 (void)
    if (y0 < 0) {
        return chunk;
    }

    // Chunk is fully in the air (= above flat level)
    if (y0 > this->flatLevel) {
        return chunk;
    }

    // Chunk is under dirt layer (= full stone)
    if (y0 + CS - 1 < this->flatLevel - DT) {
        chunk.id = this->stone;
        return chunk;
    }

    chunk.uniform = false;
    chunk.blocks.assign(Constants::Chunk::VOLUME, this->air);
    for (auto ly = 0; ly < CS; ly++) {
        for (auto lz = 0; lz < CS; lz++) {
            for (auto lx = 0; lx < CS; lx++) {
                const auto h = this->flatLevel;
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

int FlatTerrainGenerator::getStaticGroundHeight(int wx, int wz) const noexcept
{
    return this->flatLevel;
}
