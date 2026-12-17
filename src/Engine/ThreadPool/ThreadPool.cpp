#include "ThreadPool.h"

void ChunkWorkerPool::loop() const
{
    GenJob g{};
    MeshJob m{};

    for (;;) {
        switch (workQueue.pop(g, m)) {
            case WorkQueue::NONE:
                return;
            case WorkQueue::GEN: {
                auto data = std::make_unique<ChunkData>(this->terrainGenerator.generate(g.pos));
                this->genResults.push({g.pos, g.version, std::move(data)});
                break;
            }
            case WorkQueue::MESH: {
                auto mesh = std::make_unique<MeshData>();
                mesh->reserve(2048);
                ChunkMesher::buildMesh(*m.padded, this->blockRegistry, this->textureRegistry, *mesh);
                this->meshResults.push({m.pos, m.version, std::move(mesh)});
                break;
            }
        }
    }
}

ChunkWorkerPool::ChunkWorkerPool(
    WorkQueue& workQueue,
    ResultQueue<GenResult>& genResults,
    ResultQueue<MeshResult>& meshResults,
    const TerrainGenerator& generator,
    const BlockRegistry& blockRegistry,
    const TextureRegistry& textureRegistry
) :
    terrainGenerator(generator),
    blockRegistry(blockRegistry),
    textureRegistry(textureRegistry),
    workQueue(workQueue),
    genResults(genResults),
    meshResults(meshResults)
{
    const unsigned hw = std::thread::hardware_concurrency();
    const unsigned count = (hw > 1) ? (hw - 1) : 2;

    this->threads.reserve(count);
    for (unsigned i = 0; i < count; ++i) {
        this->threads.emplace_back([this] {
            loop();
        });
    }
}

ChunkWorkerPool::~ChunkWorkerPool()
{
    this->workQueue.shutdown();
    for (auto& t : this->threads) {
        if (t.joinable())
            t.join();
    }
}
