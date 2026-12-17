#ifndef FARFIELD_CHUNK_H
#define FARFIELD_CHUNK_H

#define GLM_ENABLE_EXPERIMENTAL

#pragma once

#include <iostream>
#include <algorithm>
#include <thread>
#include <atomic>
#include <array>

#include <glm/glm.hpp>
#include <glm/gtx/transform.hpp>

#include "BlockRegistry.h"
#include "ChunkData.h"
#include "ChunkPos.h"
#include "ChunkState.h"
#include "Utils.h"

struct Chunk
{
    ChunkPos position{0, 0, 0};
    ChunkData data{};
    ChunkState state{ChunkState::UNLOADED};

    uint32_t version{0};
    uint8_t readyNeighbours{0};
    bool neighboursNotified{false};

    [[nodiscard]] glm::mat4 getChunkModel() const
    {
        return glm::translate(glm::vec3(
            static_cast<float>(position.x * Constants::Chunk::SIZE),
            static_cast<float>(position.y * Constants::Chunk::SIZE),
            static_cast<float>(position.z * Constants::Chunk::SIZE)
        ));
    }
};

#endif
