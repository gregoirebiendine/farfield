#include "ChunkMesher.h"

struct FaceAxes {
    int uAxis;
    int vAxis;
    int sliceAxis;
};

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

inline constexpr FaceAxes FACE_AXES[6] = {
    {0, 1, 2}, // NORTH (-Z): u=X, v=Y, slice=Z
    {0, 1, 2}, // SOUTH (+Z): u=X, v=Y, slice=Z
    {2, 1, 0}, // WEST  (-X): u=Z, v=Y, slice=X
    {2, 1, 0}, // EAST  (+X): u=Z, v=Y, slice=X
    {0, 2, 1}, // UP    (+Y): u=X, v=Z, slice=Y
    {0, 2, 1}, // DOWN  (-Y): u=X, v=Z, slice=Y
};

inline std::array<int, 3> toLocalCoords(const int face, const int u, const int v, const int slice)
{
    const auto&[uAxis, vAxis, sliceAxis] = FACE_AXES[face];
    std::array<int, 3> pos{};

    pos[uAxis] = u;
    pos[vAxis] = v;
    pos[sliceAxis] = slice;
    return pos;
}

void ChunkMesher::buildMesh(Padded& chunkData, const BlockRegistry& blockRegistry, const TextureRegistry& textureRegistry, MeshData& out)
{
    out.clear();

    for (int face = 0; face < 6; ++face) {
        for (int slice = 0; slice < 16 ; ++slice) {
            FaceKey mask[16][16];

            for (int u = 0; u < 16; ++u) {
                for (int v = 0; v < 16; ++v) {
                    const auto [lx, ly, lz] = toLocalCoords(face, u, v, slice);
                    const Material& mat = chunkData.at(lx, ly, lz);
                    const BlockId id = mat.getBlockId();

                    // Skip AIR
                    if (blockRegistry.isAir(id))
                        continue;

                    const BlockRotation rotation = mat.getRotation();
                    const BlockMeta& meta = blockRegistry.get(id);
                    const bool transparent = meta.transparent;
                    const BlockId nextBlockId = chunkData.at(lx + DIR[face][0], ly + DIR[face][1], lz + DIR[face][2]).getBlockId();

                    // Different culling for transparent blocks vs opaque
                    if ((transparent && (nextBlockId == id || blockRegistry.isOpaque(nextBlockId))) || (!transparent && blockRegistry.isOpaque(nextBlockId)))
                        continue;

                    std::array<uint8_t, 4> ao{3, 3, 3, 3};
                    if (!transparent) {
                        for (int c = 0; c < 4; ++c)
                            ao[c] = computeAO(chunkData, blockRegistry, lx, ly, lz, face, c);
                    }

                    const auto materialFace = static_cast<MaterialFace>(face);
                    const TextureId texId = textureRegistry.getByName(getTextureName(meta, materialFace, rotation));

                    mask[u][v] = {
                        .visible = true,
                        .texId = texId,
                        .rotation = rotation,
                        .transparent = transparent,
                        .ao = ao,
                    };
                }
            }

            // GLOUTON ALGO | TODO : do a function
            for (int u = 0; u < 16; ++u) {
                for (int v = 0; v < 16; ++v) {
                    if (!mask[u][v].visible)
                        continue;

                    const auto key = mask[u][v];
                    int w = 1;
                    int h = 1;

                    // Extend greedy box horizontally
                    while (u + w < 16) {
                        if (!mask[u + w][v].visible || mask[u + w][v] != key)
                            break;
                        w = w + 1;
                    }

                    // Extend greedy box vertically
                    while (v + h < 16) {
                        bool canExtend = true;
                        for (int x = u; x < u + w; ++x) {
                            if (!mask[x][v + h].visible || mask[x][v + h] != key) {
                                canExtend = false;
                                break;
                            }
                        }
                        if (!canExtend)
                            break;
                        h++;
                    }

                    const auto& axes = FACE_AXES[face];
                    int size[3]{1, 1, 1};
                    size[axes.uAxis] = w;
                    size[axes.vAxis] = h;
                    const auto [qx, qy, qz] = toLocalCoords(face, u, v, slice);

                    emitQuad(out, qx, qy, qz, size[0], size[1], size[2], face, key.rotation, key.texId, key.ao);

                    // Reset the mask after emitting quads
                    for (int k = u; k < u + w; ++k) {
                        for (int l = v; l < v + h; ++l) {
                            mask[k][l].visible = false;
                        }
                    }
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

void ChunkMesher::emitQuad(MeshData &out, const int x, const int y, const int z, const int sx, const int sy, const int sz, const int face, BlockRotation rotation, TextureId texId, const std::array<uint8_t, 4> &ao)
{
    // Return diagonal to remove the V artifact
    const bool flip = (ao[0] + ao[2]) < (ao[1] + ao[3]);
    const std::array<int, 6> order = flip ? std::array{1, 2, 3, 1, 3, 0} : std::array{0, 1, 2, 0, 2, 3};

    const auto& axes = FACE_AXES[face];
    const int size[3] = {sx, sy, sz};
    const int su = size[axes.uAxis];
    const int sv = size[axes.vAxis];

    for (const int c : order) {
        const auto& v = FACE_CORNERS[face][c];
        out.emplace_back(
            static_cast<uint8_t>(x + v[0] * sx),
            static_cast<uint8_t>(y + v[1] * sy),
            static_cast<uint8_t>(z + v[2] * sz),
            static_cast<uint8_t>(face),
            rotation,
            static_cast<uint8_t>(v[3] * su),
            static_cast<uint8_t>(v[4] * sv),
            texId,
            ao[c]
        );
    }
}

std::string ChunkMesher::getTextureName(const BlockMeta &meta, const MaterialFace face, const BlockRotation rot)
{
    if (meta.rotation == RotationType::NONE)
        return meta.getFaceTexture(face);
    if (meta.rotation == RotationType::HORIZONTAL)
        return meta.getFaceTexture(remapHorizontal(face, rot));
    return meta.getFaceTexture(remapAxis(face, rot));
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
