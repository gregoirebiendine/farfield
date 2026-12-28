#ifndef FARFIELD_WORLD_H
#define FARFIELD_WORLD_H

#include <unordered_map>
#include <memory>
#include <ranges>
#include <unordered_set>
#include <utility>

#include "glm/glm.hpp"

#include "BlockRegistry.h"
#include "TextureRegistry.h"
#include "PrefabRegistry.h"
#include "MeshRegistry.h"
#include "ChunkMesher.h"
#include "ChunkPos.h"
#include "FlatTerrainGenerator.h"
#include "ClassicTerrainGenerator.h"
#include "Frustum.h"
#include "InputState.h"
#include "ItemRegistry.h"
#include "Padded.h"
#include "Registries.h"
#include "Settings.h"
#include "Shader.h"
#include "ITerrainGenerator.h"
#include "ThreadPool.h"
#include "ECS/ISystem.h"

constexpr int NEIGHBOUR_OFFSETS[6][3] = {
    { 0,  0, -1}, { 0,  0,  1},
    {-1,  0,  0}, { 1,  0,  0},
    { 0,  1,  0}, { 0, -1,  0}
};

class World {
    static constexpr ChunkPos SPAWN_CENTER{0, 4, 0};
    static constexpr int SPAWN_RADIUS = 1; //was 3
    static constexpr int MAX_ENTITY = 100;
    static constexpr double GPU_UPLOAD_BUDGET_MS = 2.0;

    // Game data
    const Registries& registries;
    const InputState& inputs;
    const Settings& settings;

    // World gen
    std::unique_ptr<ITerrainGenerator> terrainGenerator;
    ChunkMap chunks;
    ChunkMeshMap meshes;

    // World gen scheduling
    WorkQueue workQueue;
    ResultQueue<GenResult> genResults;
    ResultQueue<MeshResult> meshResults;
    ChunkWorkerPool workerPool;
    std::vector<std::pair<int, ChunkPos>> genCandidates;
    std::unordered_set<ChunkPos, ChunkPosHash> meshCandidates;

    // Render
    Shader shader;
    Frustum frustum{};
    bool isSimulationReady = false;

    // Entities
    ECS::Handler ecs{MAX_ENTITY};
    ECS::SystemScheduler scheduler{};
    std::vector<ECS::IEntity> entities{};
    ECS::IEntity player;

    // World gen functions
    void collectCandidates(const ChunkPos& center, int radius);
    void fillGenQueue();
    void drainGenResults();
    void fillMeshQueue();
    void drainMeshResults(double budgetMs);
    void unloadFar(const ChunkPos& center, int keepRadius);
    void markForRemesh(const ChunkPos& pos);
    [[nodiscard]] bool isAreaReady(const ChunkPos& center, int radius) const;


    public:
        explicit World(const Registries& _registries, const InputState& _inputs, const Settings& _settings);

        // Get ECS members
        ECS::Handler& getECS() { return this->ecs; }
        ECS::SystemScheduler& getECSScheduler() { return this->scheduler; }
        ECS::IEntity& getPlayerEntity() { return this->player; }

        // Get other members
        const Registries& getRegistries() const { return this->registries; }
        Shader& getShader() { return this->shader; }

        // Lifecycle
        void fill(glm::ivec3 from, glm::ivec3 to, Material mat);
        void setBlock(int wx, int wy, int wz, Material mat);
        void setBlock(int wx, int wy, int wz, const std::string& blockName);
        [[nodiscard]] Material getBlock(int wx, int wy, int wz) const;
        [[nodiscard]] Material getBlock(glm::ivec3 pos) const;
        [[nodiscard]] bool isAir(int wx, int wy, int wz) const;
        bool isEntityAt(glm::ivec3 blockPos);

        // Updates
        void update();
        void updateFrame(float aspect, float alpha);
        void render();
};

#endif
