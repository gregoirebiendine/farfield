#ifndef FARFIELD_CHUNKMESHER_H
#define FARFIELD_CHUNKMESHER_H

#include "ChunkMesh.h"
#include "Padded.h"

using ChunkMeshMap = std::unordered_map<ChunkPos, ChunkMesh, ChunkPosHash>;

struct FaceKey
{
    bool visible{false};
    TextureId texId{0};
    BlockRotation rotation{0};
    bool transparent{true};
    std::array<uint8_t, 4> ao{3, 3, 3, 3};

    bool operator==(const FaceKey&) const = default;
};

class ChunkMesher
{
    static int computeAO(const Padded& p, const BlockRegistry& blockRegistry, int x, int y, int z, int face, int corner);
    static void emitQuad(MeshData& out, int x, int y, int z, int sx, int sy, int sz, int face, BlockRotation rotation, TextureId texId, const std::array<uint8_t, 4>& ao);

    static std::string getTextureName(const BlockMeta& meta, MaterialFace face, BlockRotation rot);
    static MaterialFace remapHorizontal(MaterialFace face, BlockRotation rot);
    static MaterialFace remapAxis(MaterialFace face, BlockRotation rot);

    public:
        ChunkMesher() = default;

        static void buildMesh(Padded& chunkData, const BlockRegistry& blockRegistry, const TextureRegistry& textureRegistry, MeshData& out);
};

#endif
