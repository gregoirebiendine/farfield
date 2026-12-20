#ifndef FARFIELD_SNAPSHOTSYSTEM_H
#define FARFIELD_SNAPSHOTSYSTEM_H

#include "ECS/ISystem.h"
#include "Components/Movements.h"

namespace ECS
{
    class SnapshotSystem : public ISystem
    {
        public:
            void update(Handler& handler, [[maybe_unused]] float dt) override
            {
                auto view = handler.query<Position, PreviousPosition>();

                view.forEach([]([[maybe_unused]] EntityId id, const Position& pos, PreviousPosition& prev)
                {
                    static_cast<glm::vec3&>(prev) = pos;
                });
            }
    };
}

#endif
