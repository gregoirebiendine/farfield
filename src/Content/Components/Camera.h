#ifndef FARFIELD_CAMERA_COMP_H
#define FARFIELD_CAMERA_COMP_H

#include "glm/vec3.hpp"

namespace ECS
{
    struct Camera
    {
        float fov = 90.f;
        
        float sensitivity = 0.1f;
        float nearPlane = 0.01f;
        float farPlane = 512.f;
        float yaw = 0.f;
        float pitch = 0.f;
        glm::vec3 eyeOffset = {0.f, 1.62f, 0.0f};
    };
}

#endif
