#ifndef FARFIELD_SEED_H
#define FARFIELD_SEED_H

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <string_view>

struct RNG
{
    uint64_t s = 0;

    static constexpr uint64_t mix64(uint64_t n) noexcept
    {
        n = (n ^ (n >> 30)) * 0xBF58476D1CE4E5B9ull;
        n = (n ^ (n >> 27)) * 0x94D049BB133111EBull;
        return n ^ (n >> 31);
    }

    static uint64_t randomU64()
    {
        return mix64(static_cast<uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count()));
    }

    constexpr uint64_t next() noexcept
    {
        s += 0x9E3779B97F4A7C15ull; // 2^64 / phi (impair => période maximale)
        return mix64(s);
    }

    // Tirage sans biais dans [0, bound) via la méthode de Lemire
    [[nodiscard]] constexpr uint32_t nextInt(const uint32_t bound) noexcept
    {
        if (bound == 0)
            return 0;

        auto x = static_cast<uint32_t>(next() >> 32);
        uint64_t m = static_cast<uint64_t>(x) * bound;
        auto low = static_cast<uint32_t>(m);

        if (low < bound) {
            const uint32_t threshold = (0u - bound) % bound;
            while (low < threshold) {
                x = static_cast<uint32_t>(next() >> 32);
                m = static_cast<uint64_t>(x) * bound;
                low = static_cast<uint32_t>(m);
            }
        }
        return static_cast<uint32_t>(m >> 32);
    }

    // Tirage inclusif dans [min, max]
    [[nodiscard]] constexpr int32_t range(const int32_t min, const int32_t max) noexcept
    {
        if (max <= min)
            return min;
        return min + static_cast<int32_t>(nextInt(static_cast<uint32_t>(max - min) + 1u));
    }

    [[nodiscard]] constexpr double nextDouble() noexcept
    {
        return static_cast<double>(next() >> 11) * 0x1.0p-53;
    }

    void shuffle(uint8_t* data, const size_t n) noexcept
    {
        for (size_t i = n; i > 1; --i) {
            const size_t j = nextInt(static_cast<uint32_t>(i));
            const uint8_t tmp = data[i - 1];
            data[i - 1] = data[j];
            data[j] = tmp;
        }
    }
};

constexpr uint64_t fnv1a64(const std::string_view str) noexcept
{
    uint64_t h = 0xCBF29CE484222325ull;
    for (const char c : str) {
        h ^= static_cast<uint8_t>(c);
        h *= 0x100000001B3ull;
    }
    return h;
}

class Domain
{
    uint64_t seed = 0;

    struct Raw {};
    constexpr Domain(const uint64_t raw, Raw) noexcept : seed(raw) {}

public:
    static constexpr uint64_t ROOT_TWEAK = 0x6A09E667F3BCC909ull;

    // Constructeur racine : protège contre seed == 0 (mix64(0) == 0)
    explicit constexpr Domain(const uint64_t playerSeed) noexcept :
        seed(RNG::mix64(playerSeed ^ ROOT_TWEAK))
    {}

    [[nodiscard]] constexpr uint64_t raw() const noexcept
    {
        return seed;
    }

    // Dérivation déterministe d'un sous-domaine (sans repasser par ROOT_TWEAK)
    [[nodiscard]] constexpr Domain child(const uint64_t salt) const noexcept
    {
        return Domain{RNG::mix64(seed ^ RNG::mix64(salt + 0x9E3779B97F4A7C15ull)), Raw{}};
    }

    // Hash positionnel 2D (chaînage non-linéaire entre X et Z)
    [[nodiscard]] constexpr uint64_t hashAt(const int x, const int z) const noexcept
    {
        uint64_t h = seed;
        h = RNG::mix64(h ^ (static_cast<uint64_t>(static_cast<int64_t>(x)) * 0xA0761D6478BD642Full));
        h = RNG::mix64(h ^ (static_cast<uint64_t>(static_cast<int64_t>(z)) * 0x8EBC6AF09C88C6E3ull));
        return h;
    }

    // Hash positionnel 3D (utile pour les minerais / grottes)
    [[nodiscard]] constexpr uint64_t hashAt(const int x, const int y, const int z) const noexcept
    {
        uint64_t h = seed;
        h = RNG::mix64(h ^ (static_cast<uint64_t>(static_cast<int64_t>(x)) * 0xA0761D6478BD642Full));
        h = RNG::mix64(h ^ (static_cast<uint64_t>(static_cast<int64_t>(y)) * 0xE7037ED1A0B428DBull));
        h = RNG::mix64(h ^ (static_cast<uint64_t>(static_cast<int64_t>(z)) * 0x8EBC6AF09C88C6E3ull));
        return h;
    }

    [[nodiscard]] constexpr RNG rngAt(const int x, const int z) const noexcept
    {
        return RNG{hashAt(x, z)};
    }

    [[nodiscard]] constexpr RNG rngAt(const int x, const int y, const int z) const noexcept
    {
        return RNG{hashAt(x, y, z)};
    }
};

namespace SeedFeatures
{
    namespace Terrain
    {
        constexpr auto height     = fnv1a64("feature.terrain.height");
        constexpr auto relief     = fnv1a64("feature.terrain.relief");
        constexpr auto tree_cell  = fnv1a64("feature.terrain.tree.cell");
        constexpr auto tree_shape = fnv1a64("feature.terrain.tree.shape");
    }

    namespace Tree
    {
        constexpr auto oak      = fnv1a64("feature.tree.oak");
        constexpr auto dark_oak = fnv1a64("feature.tree.dark_oak");
        constexpr auto spruce   = fnv1a64("feature.tree.spruce");
        constexpr auto birch    = fnv1a64("feature.tree.birch");
        constexpr auto jungle   = fnv1a64("feature.tree.jungle");
        constexpr auto acacia   = fnv1a64("feature.tree.acacia");
        constexpr auto azalea   = fnv1a64("feature.tree.azalea");
        constexpr auto cherry   = fnv1a64("feature.tree.cherry");
    }

    namespace Ore
    {
        constexpr auto coal      = fnv1a64("feature.ore.coal");
        constexpr auto iron      = fnv1a64("feature.ore.iron");
        constexpr auto gold      = fnv1a64("feature.ore.gold");
        constexpr auto redstone  = fnv1a64("feature.ore.redstone");
        constexpr auto lapis     = fnv1a64("feature.ore.lapis");
        constexpr auto diamond   = fnv1a64("feature.ore.diamond");
        constexpr auto netherite = fnv1a64("feature.ore.netherite");
    }
}

struct WorldSeeds
{
    Domain root;
    Domain height;
    Domain relief;
    Domain treeCells;
    Domain treeShape;

    explicit constexpr WorldSeeds(const uint64_t playerSeed) noexcept :
        root(playerSeed),
        height(root.child(SeedFeatures::Terrain::height)),
        relief(height.child(SeedFeatures::Terrain::relief)),
        treeCells(root.child(SeedFeatures::Terrain::tree_cell)),
        treeShape(root.child(SeedFeatures::Terrain::tree_shape))
    {}
};

#endif
