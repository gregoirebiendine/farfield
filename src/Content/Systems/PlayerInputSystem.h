#ifndef FARFIELD_PLAYERINPUTSYSTEM_H
#define FARFIELD_PLAYERINPUTSYSTEM_H

#include <glm/glm.hpp>
#include <glm/ext/matrix_clip_space.hpp>

#include "InputState.h"
#include "ECS/ISystem.h"
#include "Components/CollisionBox.h"
#include "Components/PlayerInput.h"
#include "Components/Camera.h"

namespace ECS
{
    class PlayerInputSystem : public ISystem
    {
        static constexpr glm::vec3 baseHalfExtent = {0.3f, 0.9f, 0.3f};
        static constexpr glm::vec3 crouchHalfExtent = {0.3f, 0.875f, 0.3f};

        static constexpr glm::vec3 baseEyeOffset = {0.f, 1.62f, 0.0f};
        static constexpr glm::vec3 crouchEyeOffset = {0.f, 1.42f, 0.0f};

        const InputState& inputs;
        float baseFOV = 90.f;

        public:
            explicit PlayerInputSystem(const InputState& _inputs) :
                inputs(_inputs)
            {}

            void update(Handler &handler, [[maybe_unused]] float deltaTime) override
            {
                auto view = handler.query<PlayerInput, Camera, CollisionBox>();

                view.forEach([&]([[maybe_unused]] EntityId id, PlayerInput& playerInput, Camera& camera, CollisionBox& box)
                {
                    // Horizontal movement
                    playerInput.direction = {0.f, 0.f, 0.f};
                    if (inputs.isKeyDown(Inputs::Keys::W))
                        playerInput.direction.z += 1.f;
                    if (inputs.isKeyDown(Inputs::Keys::S))
                        playerInput.direction.z -= 1.f;
                    if (inputs.isKeyDown(Inputs::Keys::A))
                        playerInput.direction.x -= 1.f;
                    if (inputs.isKeyDown(Inputs::Keys::D))
                        playerInput.direction.x += 1.f;

                    // Sprint
                    if (inputs.isKeyDown(Inputs::Keys::LEFT_SHIFT)) {
                        playerInput.sprinting = true;
                        camera.fov = this->baseFOV * 1.1f;
                    }
                    if (inputs.isKeyReleased(Inputs::Keys::LEFT_SHIFT)) {
                        playerInput.sprinting = false;
                        camera.fov = this->baseFOV;
                    }

                    // Crouch - Mapped to A in AZETRY
                    if (inputs.isKeyDown(Inputs::Keys::Q)) {
                        playerInput.crouching = true;
                        box.halfExtents = crouchHalfExtent;
                        camera.eyeOffset = crouchEyeOffset;
                    }
                    if (inputs.isKeyReleased(Inputs::Keys::Q)) {
                        playerInput.crouching = false;
                        box.halfExtents = baseHalfExtent;
                        camera.eyeOffset = baseEyeOffset;
                    }

                    // Jump - buffer the input (use keyDown, not keyPressed,
                    // because keyPressed is a one-shot that can be missed
                    // on frames where the fixed timestep doesn't tick)
                    if (inputs.isKeyDown(Inputs::Keys::SPACE))
                        playerInput.jumpBufferFrames = 5;

                    if (playerInput.jumpBufferFrames > 0)
                        playerInput.jumpBufferFrames--;
                });
            }
    };
}

#endif
