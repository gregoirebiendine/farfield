#include "World.h"
#include "Viewport.h"

#include "Systems/PlayerMovementSystem.h"
#include "Systems/PlayerInputSystem.h"
#include "Systems/CameraSystem.h"
#include "Systems/RenderSystem.h"
#include "Systems/GravitySystem.h"
#include "Systems/FacingSystem.h"
#include "Systems/MovementSystem.h"
#include "Systems/CollisionSystem.h"
#include "Systems/DebugAABBSystem.h" // DEBUG - AABB outline renderer

#include "Components/Movements.h"
#include "Components/Gravity.h"
#include "Components/CollisionBox.h"
#include "Components/MeshRef.h"
#include "Components/PlayerInput.h"
#include "Components/Friction.h"
#include "ECS/EntityCreator.h"
#include "Systems/SnapshotSystem.h"

World::World(const Registries& _registries, const InputState& _inputs, const Settings& _settings) :
    registries(_registries),
    inputs(_inputs),
    settings(_settings),
    shader("World/"),
    terrainGenerator(_registries.blockRegistry, _registries.prefabRegistry, 1234),
    workerPool(workQueue, genResults, meshResults, terrainGenerator, _registries.blockRegistry, _registries.textureRegistry)
{
    // Setup entity vector
    this->entities.reserve(MAX_ENTITY);

    // Create entities (player and zombie)
    this->player = ECS::Creator::createPlayer(this->ecs, this->getRegistries());
    // this->entities.emplace_back(ECS::Creator::createZombie(this->ecs, this->getRegistries()));

    // Register ECS systems
    this->scheduler.registerSystem<ECS::SnapshotSystem>();
    this->scheduler.registerSystem<ECS::PlayerInputSystem>(this->inputs);
    this->scheduler.registerSystem<ECS::CameraSystem>(this->inputs);
    this->scheduler.registerSystem<ECS::GravitySystem>();
    this->scheduler.registerSystem<ECS::PlayerMovementSystem>();
    this->scheduler.registerSystem<ECS::FacingSystem>();
    this->scheduler.registerSystem<ECS::MovementSystem>();
    this->scheduler.registerSystem<ECS::CollisionSystem>(*this);
    // this->scheduler.registerSystem<ECS::RenderSystem>(this->registries.itemRegistry, this->registries.itemMeshRegistry, this->player.id);
    // this->scheduler.registerSystem<ECS::DebugAABBSystem>();

    // Set WorldShader uniform to use loaded textures
    this->shader.use();
    this->shader.setUniformInt("Textures", 0);
}


// ------------- World manipulation -------------

Material World::getBlock(const int wx, const int wy, const int wz) const
{
    static const BlockId air = this->registries.blockRegistry.getByName("core:air");
    const ChunkPos cp = ChunkPos::fromWorld(wx, wy, wz);
    const auto* chunk = chunkDataOf(this->chunks, cp);

    if (!chunk)
        return Material::pack(air, 0);
    return chunk->at(Maths::floorMod(wx, 16), Maths::floorMod(wy, 16), Maths::floorMod(wz, 16));
}

Material World::getBlock(const glm::ivec3 pos) const
{
    return this->getBlock(pos.x, pos.y, pos.z);
}

bool World::isAir(const int wx, const int wy, const int wz) const
{
    return this->registries.blockRegistry.isAir(this->getBlock(wx, wy, wz).getBlockId());
}

void World::setBlock(const int wx, const int wy, const int wz, const Material mat)
{
    const ChunkPos cp = ChunkPos::fromWorld(wx, wy, wz);
    const auto it = chunks.find(cp);
    if (it == chunks.end() || !hasTerrainComplete(it->second.state))
        return;

    Chunk& c = it->second;
    const int lx = Maths::floorMod(wx, 16);
    const int ly = Maths::floorMod(wy, 16);
    const int lz = Maths::floorMod(wz, 16);

    if (c.data.at(lx, ly, lz) == mat)
        return;

    c.data.set(lx, ly, lz, mat);
    ++c.version;

    this->markForRemesh(cp);
    if (lx == 0)
        this->markForRemesh(cp.offset(-1, 0, 0));
    if (lx == 15)
        this->markForRemesh(cp.offset( 1, 0, 0));
    if (ly == 0)
        this->markForRemesh(cp.offset(0, -1, 0));
    if (ly == 15)
        this->markForRemesh(cp.offset(0,  1, 0));
    if (lz == 0)
        this->markForRemesh(cp.offset(0, 0, -1));
    if (lz == 15)
        this->markForRemesh(cp.offset(0, 0,  1));
}

void World::setBlock(const int wx, const int wy, const int wz, const std::string& blockName)
{
    const BlockId id = this->registries.blockRegistry.getByName(blockName);
    this->setBlock(wx, wy, wz, Material::pack(id, 0));
}

void World::fill(const glm::ivec3 from, const glm::ivec3 to, const Material mat)
{
    for (int z = from.z; z <= to.z; ++z)
        for (int y = from.y; y <= to.y; ++y)
            for (int x = from.x; x <= to.x; ++x)
                this->setBlock(x, y, z, mat);
}

bool World::isEntityAt(const glm::ivec3 blockPos)
{
    const auto blockMin = glm::vec3(blockPos);
    const glm::vec3 blockMax = blockMin + 1.0f;

    bool found = false;

    auto view = this->ecs.query<ECS::Position, ECS::CollisionBox>();
    auto& rotPool = this->ecs.getPool<ECS::Rotation>();

    view.forEach([&]([[maybe_unused]] ECS::EntityId id, const ECS::Position& pos, const ECS::CollisionBox& box) {
        const float yaw = rotPool.has(id) ? rotPool.get(id).y : 0.0f;
        const glm::vec3 halfExt = box.halfExtents;
        const ECS::AABB aabb = ECS::computeAABB(pos, halfExt);

        if (blockMin.x < aabb.max.x && blockMax.x > aabb.min.x &&
            blockMin.y < aabb.max.y && blockMax.y > aabb.min.y &&
            blockMin.z < aabb.max.z && blockMax.z > aabb.min.z)
        {
            found = true;
        }
    });

    return found;
}


// ------------- World lifecycle -------------

void World::update()
{
    // Update ECS
    if (this->isSimulationReady)
        this->scheduler.update(this->ecs, Viewport::dt);
    else
        this->isSimulationReady = this->isAreaReady(SPAWN_CENTER, SPAWN_RADIUS);

    const auto& playerPos = this->ecs.getComponent<ECS::Position>(this->player);
    const ChunkPos center = ChunkPos::fromWorld(playerPos);
    const int viewDist = settings.getViewDistance();

    this->collectCandidates(center, viewDist);
    this->fillGenQueue();
    this->drainGenResults();
    this->fillMeshQueue();
    this->drainMeshResults(GPU_UPLOAD_BUDGET_MS);
    this->unloadFar(center, viewDist + 2);

    // DEBUG - Update AABB debug renderer matrices
    // auto& debugAABB = this->scheduler.getSystem<ECS::DebugAABBSystem>();
    // debugAABB.setProjectionMatrix(p);
    // debugAABB.setViewMatrix(v);
}

void World::updateFrame(const float aspect, const float alpha)
{
    if (!this->isSimulationReady)
        return;

    auto& cameraSystem = this->scheduler.getSystem<ECS::CameraSystem>();
    // auto& renderSystem = this->scheduler.getSystem<ECS::RenderSystem>();

    cameraSystem.setAspect(aspect);
    cameraSystem.updateLook(this->ecs);
    cameraSystem.updateMatrices(this->ecs, alpha);

    const auto& v = cameraSystem.getViewMatrix();
    const auto& p = cameraSystem.getProjectionMatrix();

    // renderSystem.setProjectionMatrix(p);
    // renderSystem.setViewMatrix(v);
    this->shader.setProjectionMatrix(p);
    this->shader.setViewMatrix(v);
    this->frustum.update(p * v);
}

void World::render()
{
    this->shader.use();

    // Render chunks
    for (const auto& [pos, chunk] : this->chunks) {
        if (!hasTerrainComplete(chunk.state))
            continue;

        const auto mit = this->meshes.find(pos);
        if (mit == this->meshes.end() || !mit->second.hasGeometry())
            continue;

        const glm::vec3 minCorner(pos.x * 16.0f, pos.y * 16.0f, pos.z * 16.0f);
        if (!this->frustum.isBoxVisible(minCorner, minCorner + glm::vec3(16.0f)))
            continue;

        this->shader.setModelMatrix(chunk.getChunkModel());
        mit->second.render();
    }

    // Render ECS
    this->scheduler.render(this->ecs);
}

bool World::isAreaReady(const ChunkPos& center, const int radius) const
{
    for (int dz = -radius; dz <= radius; ++dz)
        for (int dy = -radius; dy <= radius; ++dy)
            for (int dx = -radius; dx <= radius; ++dx) {
                const auto it = this->chunks.find(center.offset(dx, dy, dz));
                if (it == this->chunks.end() || it->second.state != ChunkState::READY)
                    return false;
            }
    return true;
}

void World::markForRemesh(const ChunkPos& pos)
{
    const auto it = this->chunks.find(pos);
    if (it == this->chunks.end() || !hasTerrainComplete(it->second.state))
        return;

    it->second.state = ChunkState::TERRAIN_DONE;
    this->meshCandidates.insert(pos);
}

void World::collectCandidates(const ChunkPos& center, const int radius)
{
    this->genCandidates.clear();
    for (int dy = -radius; dy <= radius; ++dy) {
        for (int dz = -radius; dz <= radius; ++dz) {
            for (int dx = -radius; dx <= radius; ++dx) {
                const int d2 = dx * dx + dy * dy + dz * dz;
                if (d2 > radius * radius)
                    continue;

                const ChunkPos p = center.offset(dx, dy, dz);
                const auto it = this->chunks.find(p);
                if (it != this->chunks.end() && it->second.state != ChunkState::UNLOADED)
                    continue;

                this->genCandidates.emplace_back(d2, p);
            }
        }
    }

    std::ranges::sort(this->genCandidates, [](const auto& a, const auto& b) {
        return a.first > b.first;
    });
}

void World::fillGenQueue()
{
    const size_t target = 3 * this->workerPool.threadCount();

    while (this->workQueue.genSize() < target && !this->genCandidates.empty()) {
        const ChunkPos p = this->genCandidates.back().second;
        this->genCandidates.pop_back();

        Chunk& c = this->chunks[p];
        c.position = p;
        if (c.state != ChunkState::UNLOADED)
            continue;

        c.state = ChunkState::TERRAIN_PENDING;
        this->workQueue.pushGen({p, c.version});
    }
}

void World::drainGenResults()
{
    GenResult r;

    while (this->genResults.tryPop(r)) {
        const auto it = this->chunks.find(r.pos);
        if (it == this->chunks.end())
            continue;

        Chunk& c = it->second;
        if (c.version != r.version || hasTerrainComplete(c.state))
            continue;

        c.data = std::move(*r.data);
        c.state = ChunkState::TERRAIN_DONE;

        if (!c.neighboursNotified) {
            c.neighboursNotified = true;
            for (const auto& off : NEIGHBOUR_OFFSETS) {
                const ChunkPos np = r.pos.offset(off[0], off[1], off[2]);
                Chunk& n = this->chunks[np];
                n.position = np;
                ++n.readyNeighbours;
            }
        }

        this->meshCandidates.insert(r.pos);
        for (const auto& off : NEIGHBOUR_OFFSETS)
            this->meshCandidates.insert(r.pos.offset(off[0], off[1], off[2]));
    }
}

void World::fillMeshQueue()
{
    const size_t target = 2 * this->workerPool.threadCount();
    for (auto it = this->meshCandidates.begin(); it != this->meshCandidates.end(); ) {
        if (this->workQueue.meshSize() >= target)
            break;

        const auto wit = this->chunks.find(*it);
        if (wit == this->chunks.end()
            || wit->second.state != ChunkState::TERRAIN_DONE
            || wit->second.readyNeighbours < 6)
        {
            ++it;
            continue;
        }

        Chunk& c = wit->second;

        // Treeshake uniform air chunks
        if (c.data.uniform && this->registries.blockRegistry.isAir(c.data.id.getBlockId())) {
            c.state = ChunkState::READY;
            this->meshes.erase(*it);
            it = this->meshCandidates.erase(it);
            continue;
        }

        if (c.readyNeighbours < 6) {
            ++it;
            continue;
        }

        auto view = std::make_unique<Padded>();
        extractPadded(this->chunks, *it, *view);

        c.state = ChunkState::MESH_PENDING;
        this->workQueue.pushMesh({*it, c.version, std::move(view)});
        it = meshCandidates.erase(it);
    }
}

void World::drainMeshResults(const double budgetMs)
{
    const auto t0 = std::chrono::steady_clock::now();
    MeshResult r;

    while (this->meshResults.tryPop(r)) {
        const auto it = this->chunks.find(r.pos);
        if (it != this->chunks.end()) {
            Chunk& c = it->second;
            if (c.version == r.version && c.state >= ChunkState::MESH_PENDING) {
                auto& mesh = this->meshes.try_emplace(r.pos, r.pos).first->second;
                mesh.upload(*r.mesh);
                c.state = ChunkState::READY;
            }
        }

        const double elapsedMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        if (elapsedMs > budgetMs)
            break;
    }
}

void World::unloadFar(const ChunkPos& center, const int keepRadius)
{
    const int maxD2 = keepRadius * keepRadius;

    for (auto it = this->chunks.begin(); it != this->chunks.end(); ) {
        const ChunkPos& p = it->first;
        const int dx = p.x - center.x;
        const int dy = p.y - center.y;
        const int dz = p.z - center.z;

        if (dx * dx + dy * dy + dz * dz <= maxD2) {
            ++it;
            continue;
        }

        if (it->second.neighboursNotified) {
            for (const auto& off : NEIGHBOUR_OFFSETS) {
                const auto nit = this->chunks.find(p.offset(off[0], off[1], off[2]));
                if (nit != this->chunks.end() && nit->second.readyNeighbours > 0)
                    --nit->second.readyNeighbours;
            }
        }

        this->meshes.erase(p);
        this->meshCandidates.erase(p);
        it = this->chunks.erase(it);
    }
}
