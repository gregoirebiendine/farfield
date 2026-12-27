#ifndef FARFIELD_ITERRAINGENERATOR_H
#define FARFIELD_ITERRAINGENERATOR_H

#include "ChunkData.h"

class ITerrainGenerator
{
    public:
        virtual ~ITerrainGenerator() = default;
        [[nodiscard]] virtual ChunkData generate(const ChunkPos& cp) const = 0;
};

#endif
