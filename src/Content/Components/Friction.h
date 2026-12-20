#ifndef FARFIELD_FRICTION_H
#define FARFIELD_FRICTION_H

namespace ECS {
    struct Friction {
        float tauGround = 0.083f; // unit/s
        float tauAir = 0.53f;     // unit/s
    };
}

#endif
