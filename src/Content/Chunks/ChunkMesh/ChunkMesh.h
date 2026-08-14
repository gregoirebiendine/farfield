#ifndef FARFIELD_CHUNKMESH_H
#define FARFIELD_CHUNKMESH_H

#include <vector>

#include "Chunk.h"
#include "VAO.h"
#include "VAOVertices.h"

using MeshData = std::vector<PackedBlockVertex>;

class ChunkMesh {
    ChunkPos position{};
    VAO buffer{};
    uint64_t vertexCount{0};

    public:
        ChunkMesh() = default;
        explicit ChunkMesh(const ChunkPos& pos);

        void upload(const MeshData& data);
        void render() const;
        [[nodiscard]] bool hasGeometry() const;
};

#endif
