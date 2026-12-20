#ifndef FARFIELD_GRAVITY_H
#define FARFIELD_GRAVITY_H

namespace ECS {
    struct Gravity {
        float strength = 31.8f; // blocks/s²
        float drag = 0.6676f;   // unit/s

        float terminalVelocity = -90.0f; // blocks/s - for safety only
    };
}

#endif
