#ifndef FARFIELD_THREADPOOL_H
#define FARFIELD_THREADPOOL_H

#pragma once

#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <vector>

#include "Padded.h"
#include "TerrainGenerator.h"
#include "ChunkMesher.h"
#include "ChunkData.h"

struct GenJob
{
    ChunkPos pos;
    uint32_t version{0};
};

struct GenResult
{
    ChunkPos pos;
    uint32_t version{0};
    std::unique_ptr<ChunkData> data;
};

struct MeshJob
{
    ChunkPos pos;
    uint32_t version{0};
    std::unique_ptr<Padded> padded;
};

struct MeshResult
{
    ChunkPos pos;
    uint32_t version{0};
    std::unique_ptr<MeshData> mesh;
};

template <typename T>
class ResultQueue
{
    mutable std::mutex m_;
    std::condition_variable cv_;
    std::queue<T> q_;

    public:
        void push(T value)
        {
            {
                std::lock_guard lock(this->m_);
                this->q_.push(std::move(value));
            }
            this->cv_.notify_one();
        }

        bool tryPop(T& out)
        {
            std::lock_guard lock(this->m_);
            if (this->q_.empty())
                return false;
            out = std::move(this->q_.front());
            this->q_.pop();
            return true;
        }

        [[nodiscard]] size_t size() const
        {
            std::lock_guard lock(this->m_);
            return q_.size();
        }
};

class WorkQueue
{
    mutable std::mutex m_;
    std::condition_variable cv_;
    std::queue<GenJob> genJobs;
    std::queue<MeshJob> meshJobs;
    bool shouldStop = false;

    public:
        enum Taken {
            NONE = 0,
            GEN = 1,
            MESH = 2
        };

        void pushGen(GenJob job)
        {
            {
                std::lock_guard lock(this->m_);
                this->genJobs.push(std::move(job));
            }
            this->cv_.notify_one();
        }

        void pushMesh(MeshJob job)
        {
            {
                std::lock_guard lock(this->m_);
                this->meshJobs.push(std::move(job));
            }
            this->cv_.notify_one();
        }

        Taken pop(GenJob& outGen, MeshJob& outMesh)
        {
            std::unique_lock lock(this->m_);
            this->cv_.wait(lock, [this] {
                return this->shouldStop || !this->genJobs.empty() || !this->meshJobs.empty();
            });

            if (!this->meshJobs.empty()) {
                outMesh = std::move(this->meshJobs.front());
                this->meshJobs.pop();
                return MESH;
            }
            if (!this->genJobs.empty()) {
                outGen = std::move(this->genJobs.front());
                this->genJobs.pop();
                return GEN;
            }
            return NONE;
        }

        void shutdown()
        {
            {
                std::lock_guard lock(this->m_);
                this->shouldStop = true;
            }
            this->cv_.notify_all();
        }

        [[nodiscard]] size_t genSize() const
        {
            std::lock_guard lock(this->m_);
            return this->genJobs.size();
        }
        [[nodiscard]] size_t meshSize() const
        {
            std::lock_guard lock(this->m_);
            return this->meshJobs.size();
        }
};

class ChunkWorkerPool
{
    const TerrainGenerator& terrainGenerator;
    const BlockRegistry& blockRegistry;
    const TextureRegistry& textureRegistry;

    WorkQueue& workQueue;
    ResultQueue<GenResult>& genResults;
    ResultQueue<MeshResult>& meshResults;
    std::vector<std::thread> threads;

    void loop() const;

    public:
        ChunkWorkerPool(
            WorkQueue& workQueue,
            ResultQueue<GenResult>& genResults,
            ResultQueue<MeshResult>& meshResults,
            const TerrainGenerator& generator,
            const BlockRegistry& blockRegistry,
            const TextureRegistry& textureRegistry
        );
        ~ChunkWorkerPool();

        ChunkWorkerPool(const ChunkWorkerPool&) = delete;
        ChunkWorkerPool& operator=(const ChunkWorkerPool&) = delete;

        [[nodiscard]] size_t threadCount() const noexcept
        {
            return threads.size();
        }
};


#endif
