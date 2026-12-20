#ifndef FARFIELD_GRAVITY_H
#define FARFIELD_GRAVITY_H

namespace ECS {
    struct Gravity {
        float strength = 0.00884f;
        float drag = 0.99328f;

        float terminalVelocity = -1.5f; // Not needed as drag will limit gravity to ~ -1.3
    };
}

#endif
