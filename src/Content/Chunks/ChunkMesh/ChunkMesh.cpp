#include "ChunkMesh.h"

ChunkMesh::ChunkMesh(const ChunkPos& pos) :
    position(pos)
{}

void ChunkMesh::upload(const MeshData& data)
{
    // Store vertex count of the MeshData
    this->vertexCount = data.size();

    // Upload to buffer (VAO) if MashData is populated
    if (this->hasGeometry()) {
        this->buffer.bind();
        this->buffer.storeBlockData(data);
        this->buffer.unbind();
    }
}

void ChunkMesh::render() const
{
    if (this->hasGeometry())
        this->buffer.draw();
}

bool ChunkMesh::hasGeometry() const
{
    return this->vertexCount > 0;
}
