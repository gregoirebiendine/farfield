#ifndef FARFIELD_NOISE_H
#define FARFIELD_NOISE_H

#include <cmath>
#include <stdint.h>
#include "Seed.h"

namespace TerrainNoise
{
    inline float smoothstep(const float t) noexcept
    {
        return t * t * (3.0f - 2.0f * t);
    }

    inline float latticeValue(const Domain& d, const int x, const int z) noexcept
    {
        return static_cast<float>(d.hashAt(x, z) >> 40) * (1.0f / 16777216.0f);
    }

    inline float valueNoise(const Domain& d, const float x, const float z) noexcept
    {
        const int xi = static_cast<int>(std::floor(x));
        const int zi = static_cast<int>(std::floor(z));

        const float u = smoothstep(x - static_cast<float>(xi));
        const float v = smoothstep(z - static_cast<float>(zi));

        const float a = latticeValue(d, xi,     zi);
        const float b = latticeValue(d, xi + 1, zi);
        const float c = latticeValue(d, xi,     zi + 1);
        const float e = latticeValue(d, xi + 1, zi + 1);

        const float ab = a + (b - a) * u;
        const float ce = c + (e - c) * u;
        return ab + (ce - ab) * v;
    }

    inline float fbm(const Domain& d, const float x, const float z, const int octaves, float freq, const float lacunarity = 2.0f, const float gain = 0.5f) noexcept
    {
        float sum = 0.0f;
        float amp = 1.0f;
        float norm = 0.0f;

        for (int o = 0; o < octaves; ++o) {
            const Domain oct = d.child(static_cast<uint64_t>(o) + 0x100ull);
            sum += amp * valueNoise(oct, x * freq, z * freq);
            norm += amp;
            amp *= gain;
            freq *= lacunarity;
        }
        return (norm > 0.0f) ? (sum / norm) : 0.0f;
    }

    // Handles ground height without calculating chunks
    inline int groundHeight(const WorldSeeds& seeds, const int wx, const int wz) noexcept
    {
        const float x = static_cast<float>(wx);
        const float z = static_cast<float>(wz);

        const float base = fbm(seeds.height, x, z, 4, 0.010f);
        const float relief = fbm(seeds.relief, x, z, 2, 0.045f);
        return static_cast<int>(40.0f + 30.0f * base + 6.0f * relief);
    }
}

#endif
