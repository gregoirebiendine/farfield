#include "ATerrainGenerator.h"

ATerrainGenerator::ATerrainGenerator(const BlockRegistry& _blockRegistry, const PrefabRegistry& _prefabRegistry, const uint64_t playerSeed) : blockRegistry
    {_blockRegistry},
    prefabRegistry{_prefabRegistry},
    seeds(playerSeed),
    bedrock(Material::pack(this->blockRegistry.getByName("core:bedrock"), 0)),
    stone(Material::pack(this->blockRegistry.getByName("core:stone"), 0)),
    dirt(Material::pack(this->blockRegistry.getByName("core:dirt"), 0)),
    grass(Material::pack(this->blockRegistry.getByName("core:grass"), 0)),
    air(Material::pack(this->blockRegistry.getByName("core:air"), 0)),
    oakLeaves(Material::pack(this->blockRegistry.getByName("core:oak_leaves"), 0)),
    oakTree1(this->prefabRegistry.getByName("oak_tree_1"))
{}

void ATerrainGenerator::generateDecoration(const ChunkPos &cp, ChunkData &chunkData) const
{
    const int x0 = cp.x * CS;
    const int y0 = cp.y * CS;
    const int z0 = cp.z * CS;

    // Halo + TREE_MAX_R (neighbor chunks)
    const int minCellX = Maths::floorDiv(x0 - TREE_R, TREE_CELL);
    const int maxCellX = Maths::floorDiv(x0 + CS - 1 + TREE_R, TREE_CELL);
    const int minCellZ = Maths::floorDiv(z0 - TREE_R, TREE_CELL);
    const int maxCellZ = Maths::floorDiv(z0 + CS - 1 + TREE_R, TREE_CELL);

    const PrefabMeta& oakTreePrefab = this->prefabRegistry.get(this->oakTree1);

    for (int cz = minCellZ; cz <= maxCellZ; ++cz) {
        for (int cx = minCellX; cx <= maxCellX; ++cx) {
            int tx = 0;
            int tz = 0;

            if (!this->hasTreeInCell(cx, cz, tx, tz))
                continue;

            const int ground = this->getStaticGroundHeight(tx, tz);
            if (ground < Constants::Generation::SEA_LEVEL)
                continue;

            const int ty = ground + 1;
            if (ty > y0 + CS - 1 + TREE_H || ty + TREE_H < y0)
                continue;
            if (ty + TREE_H < y0)
                continue;

            // To add variants :
            // RNG rng = seeds.treeShape.rngAt(tx, tz);
            // if (blockBelow == grassMat.getBlockId())
            this->stampPrefab(chunkData, cp, tx, ty, tz, oakTreePrefab);
        }
    }
}

bool ATerrainGenerator::hasTreeInCell(const int cellX, const int cellZ, int &outTx, int &outTz) const noexcept
{
    const uint64_t h = this->seeds.treeCells.hashAt(cellX, cellZ);

    // 40%
    if (h % 100 >= 40)
        return false;

    // Use different parts of the hash to avoid same offset on different cells
    outTx = cellX * TREE_CELL + static_cast<int>((h >> 16) % TREE_CELL);
    outTz = cellZ * TREE_CELL + static_cast<int>((h >> 32) % TREE_CELL);
    return true;
}

int ATerrainGenerator::getStaticGroundHeight(int wx, int wz) const noexcept
{
     return TerrainNoise::groundHeight(this->seeds, wx, wz);
}

void ATerrainGenerator::stampPrefab(ChunkData& chunkData, const ChunkPos& cp, const int tx, const int ty, const int tz, const PrefabMeta& prefab) const
{
    for (const auto& b : prefab.blocks) {
        assert(b.x >= -TREE_R && b.x <= TREE_R);
        assert(b.z >= -TREE_R && b.z <= TREE_R);
        assert(b.y >= 0 && b.y < TREE_H);

        this->stampBlock(chunkData, cp, tx + b.x, ty + b.y, tz + b.z, b.mat);
    }
}

void ATerrainGenerator::stampBlock(ChunkData& chunkData, const ChunkPos& cp, const int wx, const int wy, const int wz, const Material mat) const
{
    const int lx = wx - cp.x * CS;
    const int ly = wy - cp.y * CS;
    const int lz = wz - cp.z * CS;

    // Clip blocks outside the chunk
    if (lx < 0 || lx >= CS || ly < 0 || ly >= CS || lz < 0 || lz >= CS)
        return;

    // Leaves don't override blocks
    const Material existing = chunkData.at(lx, ly, lz);
    if (!this->blockRegistry.isAir(existing.getBlockId()) && mat.isSameBlock(this->oakLeaves))
        return;
    chunkData.set(lx, ly, lz, mat);
}
