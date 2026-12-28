#ifndef FARFIELD_PLAYERMOVEMENTSYSTEM_H
#define FARFIELD_PLAYERMOVEMENTSYSTEM_H

#include <cmath>

#include "ECS/ISystem.h"
#include "CameraSystem.h"
#include "Components/Movements.h"
#include "Components/PlayerInput.h"
#include "Components/Camera.h"
#include "Components/CollisionBox.h"
#include "Components/Friction.h"

namespace ECS
{
    class PlayerMovementSystem : public ISystem
    {
        // Blocks per second
        static constexpr float WALK_SPEED = 4.317f;
        static constexpr float SPRINT_SPEED = WALK_SPEED * 1.3f; // +30%
        static constexpr float CROUCH_SPEED = WALK_SPEED * 0.33f; // -66%
        static constexpr float JUMP_SPEED = 9.0f;

        public:
            void update(Handler &handler, const float deltaTime) override
            {
                auto view = handler.query<PlayerInput, Camera, Velocity, CollisionBox>();
                auto& frictionPool = handler.getPool<Friction>();

                view.forEach([&](const EntityId id, PlayerInput& input, const Camera& camera, Velocity& vel, const CollisionBox& box) {
                    constexpr Friction fallback{};
                    const auto&[tauGround, tauAir] = frictionPool.has(id) ? frictionPool.get(id) : fallback;

                    // Jump
                    if (box.isGrounded && input.jumpBufferFrames > 0) {
                        vel.y = JUMP_SPEED;
                        input.jumpBufferFrames = 0;
                    }

                    // Horizontal movement
                    const glm::vec3 forward = CameraSystem::getForwardVector(camera);
                    const glm::vec3 flatForward = glm::normalize(glm::vec3{forward.x, 0, forward.z});
                    const glm::vec3 right = glm::cross(flatForward, {0, 1, 0});

                    glm::vec3 wishDir = right * input.direction.x + flatForward * input.direction.z;
                    if (glm::length(wishDir) > 0.f)
                        wishDir = glm::normalize(wishDir);

                    const float tau = box.isGrounded ? tauGround : tauAir;
                    const float k = 1.f - std::exp(-deltaTime / tau);
                    float speed = WALK_SPEED;

                    if (input.crouching)
                        speed = CROUCH_SPEED;
                    else if (input.direction.z == 1 && input.sprinting)
                        speed = SPRINT_SPEED;

                    const glm::vec2 target = glm::vec2{wishDir.x, wishDir.z} * speed;
                    glm::vec2 hVel{vel.x, vel.z};
                    hVel += (target - hVel) * k;
                    vel.x = hVel.x;
                    vel.z = hVel.y;
                });
            }
    };
}

#endif
