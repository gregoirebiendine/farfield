#include "FlatTerrainGenerator.h"

FlatTerrainGenerator::FlatTerrainGenerator(const BlockRegistry& _blockRegistry, const PrefabRegistry& _prefabRegistry, const uint64_t playerSeed) :
    ATerrainGenerator(_blockRegistry, _prefabRegistry, playerSeed),
    flatLevel(64),
    layers({
        {0, this->materials.bedrock},
        {flatLevel, this->materials.grass}
    }, {
        {1, this->materials.dirt},
        {DIRT_THICKNESS, this->materials.stone},
    })
{}

ChunkData FlatTerrainGenerator::generate(const ChunkPos &cp) const
{
    ChunkData chunkData = this->generateTerrain(cp);
    const int y0 = cp.y * CS;

    // TODO : Should be removed because flat terrain doesn't have trees (currenlty kept for debugging)
    if (y0 <= this->flatLevel + TREE_H && y0 + CS - 1 >= this->flatLevel)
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

    chunk.uniform = false;
    chunk.blocks.assign(Constants::Chunk::VOLUME, this->materials.air);
    for (auto ly = 0; ly < CS; ly++) {
        for (auto lz = 0; lz < CS; lz++) {
            for (auto lx = 0; lx < CS; lx++) {
                const auto wy = y0 + ly;
                Material currentMaterial = this->materials.air;

                if (wy <= this->flatLevel)
                    currentMaterial = this->layers.get(wy, this->flatLevel);
                chunk.blocks[ChunkPos::localCoordsToIndex(lx, ly, lz)] = currentMaterial;
            }
        }
    }
    return chunk;
}

int FlatTerrainGenerator::getStaticGroundHeight(int wx, int wz) const noexcept
{
    return static_cast<int>(this->flatLevel);
}
