#include "ChunkMesher.h"

inline constexpr int DIR[6][3] = {
    { 0,  0, -1}, // NORTH (-Z)
    { 0,  0,  1}, // SOUTH (+Z)
    {-1,  0,  0}, // WEST  (-X)
    { 1,  0,  0}, // EAST  (+X)
    { 0,  1,  0}, // UP    (+Y)
    { 0, -1,  0}  // DOWN  (-Y)
};

inline constexpr uint8_t FACE_CORNERS[6][4][5] = {
    {{0,0,0, 0,0}, {0,1,0, 0,1}, {1,1,0, 1,1}, {1,0,0, 1,0}}, // NORTH (-Z)
    {{0,0,1, 1,0}, {1,0,1, 0,0}, {1,1,1, 0,1}, {0,1,1, 1,1}}, // SOUTH (+Z)
    {{0,0,0, 1,0}, {0,0,1, 0,0}, {0,1,1, 0,1}, {0,1,0, 1,1}}, // WEST  (-X)
    {{1,0,0, 0,0}, {1,1,0, 0,1}, {1,1,1, 1,1}, {1,0,1, 1,0}}, // EAST  (+X)
    {{0,1,0, 1,0}, {0,1,1, 1,1}, {1,1,1, 0,1}, {1,1,0, 0,0}}, // UP    (+Y)
    {{0,0,0, 1,1}, {1,0,0, 0,1}, {1,0,1, 0,0}, {0,0,1, 1,0}}  // DOWN  (-Y)
};

void ChunkMesher::buildMesh(Padded& chunkData, const BlockRegistry& blockRegistry, const TextureRegistry& textureRegistry, MeshData& out)
{
    out.clear();

    for (auto ly = 0; ly < Padded::CS; ly++) {
        for (auto lz = 0; lz < Padded::CS; lz++) {
            for (auto lx = 0; lx < Padded::CS; lx++) {
                const Material& mat = chunkData.at(lx, ly, lz);

                // Skip AIR
                if (blockRegistry.isAir(mat))
                    continue;

                const BlockId id = mat.getBlockId();
                const BlockRotation rotation = mat.getRotation();
                const BlockMeta& meta = blockRegistry.get(id);
                const bool transparent = meta.transparent;

                for (int face = 0; face < 6; ++face) {
                    const BlockId nextBlockId = chunkData.at(lx + DIR[face][0], ly + DIR[face][1], lz + DIR[face][2]).getBlockId();

                    // Different culling for transparent blocks vs opaque
                    if ((transparent && (nextBlockId == id || blockRegistry.isOpaque(nextBlockId))) || (!transparent && blockRegistry.isOpaque(nextBlockId)))
                        continue;

                    std::array<int, 4> ao{3, 3, 3, 3};
                    if (!transparent) {
                        for (int c = 0; c < 4; ++c)
                            ao[c] = ChunkMesher::computeAO(chunkData, blockRegistry, lx, ly, lz, face, c);
                    }

                    const auto materialFace = static_cast<MaterialFace>(face);
                    const TextureId texId = textureRegistry.getByName(ChunkMesher::getTextureName(meta, materialFace, rotation));
                    ChunkMesher::emitQuad(out, lx, ly, lz, face, rotation, texId, ao);
                }
            }
        }
    }
}

int ChunkMesher::computeAO(const Padded &p, const BlockRegistry &blockRegistry, const int x, const int y, const int z, const int face, const int corner)
{
    const int nx = DIR[face][0];
    const int ny = DIR[face][1];
    const int nz = DIR[face][2];

    const int ox = FACE_CORNERS[face][corner][0] ? 1 : -1;
    const int oy = FACE_CORNERS[face][corner][1] ? 1 : -1;
    const int oz = FACE_CORNERS[face][corner][2] ? 1 : -1;

    int t1[3]{0, 0, 0};
    int t2[3]{0, 0, 0};
    if (nx != 0) {
        t1[1] = oy; t2[2] = oz;
    } else if (ny != 0) {
        t1[0] = ox; t2[2] = oz;
    } else {
        t1[0] = ox; t2[1] = oy;
    }

    const bool s1 = blockRegistry.isOpaque(p.at(x + nx + t1[0], y + ny + t1[1], z + nz + t1[2]).getBlockId());
    const bool s2 = blockRegistry.isOpaque(p.at(x + nx + t2[0], y + ny + t2[1], z + nz + t2[2]).getBlockId());
    const bool dg = blockRegistry.isOpaque(p.at(x + nx + t1[0] + t2[0], y + ny + t1[1] + t2[1], z + nz + t1[2] + t2[2]).getBlockId());

    if (s1 && s2)
        return 0;
    return 3 - (static_cast<int>(s1) + static_cast<int>(s2) + static_cast<int>(dg));
}

void ChunkMesher::emitQuad(MeshData &out, const int x, const int y, const int z, const int face, BlockRotation rotation, TextureId texId, const std::array<int, 4> &ao)
{
    // Return diagonal to remove the V artifact
    const bool flip = (ao[0] + ao[2]) < (ao[1] + ao[3]);
    const std::array<int, 6> order = flip ? std::array{1, 2, 3, 1, 3, 0} : std::array{0, 1, 2, 0, 2, 3};

    for (const int c : order) {
        const auto& v = FACE_CORNERS[face][c];
        out.emplace_back(
            static_cast<uint8_t>(x + v[0]),
            static_cast<uint8_t>(y + v[1]),
            static_cast<uint8_t>(z + v[2]),
            static_cast<uint8_t>(face),
            rotation,
            v[3],
            v[4],
            texId,
            static_cast<uint8_t>(ao[c])
        );
    }
}

std::string ChunkMesher::getTextureName(const BlockMeta &meta, const MaterialFace face, const BlockRotation rot)
{
    if (meta.rotation == RotationType::NONE)
        return meta.getFaceTexture(face);
    if (meta.rotation == RotationType::HORIZONTAL)
        return meta.getFaceTexture(ChunkMesher::remapHorizontal(face, rot));
    return meta.getFaceTexture(ChunkMesher::remapAxis(face, rot));
}

MaterialFace ChunkMesher::remapHorizontal(const MaterialFace face, const BlockRotation rot)
{
    if (face == UP || face == DOWN)
        return face;

    constexpr MaterialFace TABLE[4][4] = {
        {NORTH, SOUTH, WEST, EAST},
        {SOUTH, NORTH, EAST, WEST},
        {EAST,  WEST,  NORTH, SOUTH},
        {WEST,  EAST,  SOUTH, NORTH}
    };
    return TABLE[rot & 3][face];
}

MaterialFace ChunkMesher::remapAxis(const MaterialFace face, const BlockRotation rot)
{
    if (rot == 5) {
        switch (face) {
            case UP:    return SOUTH;
            case DOWN:  return NORTH;
            case NORTH: return DOWN;
            case SOUTH: return UP;
            default:    return face;
        }
    }
    if (rot == 6) {
        switch (face) {
            case UP:    return EAST;
            case DOWN:  return WEST;
            case EAST:  return DOWN;
            case WEST:  return UP;
            default:    return face;
        }
    }
    return face;
}
