#ifndef FARFIELD_TERRAINLAYERS_H
#define FARFIELD_TERRAINLAYERS_H

#include <algorithm>
#include <vector>

#include "Material.h"

struct StaticTerrainLayer {
    unsigned int layer_y;
    Material mat;
};

struct RelativeTerrainLayer {
    unsigned int depth;
    Material mat;
};

class TerrainLayers {
    std::vector<StaticTerrainLayer> staticLayers{};
    std::vector<RelativeTerrainLayer> relativeLayers{};

    public:
        explicit TerrainLayers(std::vector<StaticTerrainLayer> _staticLayers, std::vector<RelativeTerrainLayer> _relativeLayers) :
            staticLayers(std::move(_staticLayers)),
            relativeLayers(std::move(_relativeLayers))
        {
            std::ranges::sort(this->staticLayers, [](const StaticTerrainLayer& a, const StaticTerrainLayer& b) {
                return a.layer_y < b.layer_y;
            });

            std::ranges::sort(this->relativeLayers, [](const RelativeTerrainLayer& a, const RelativeTerrainLayer& b) {
                return a.depth < b.depth;
            });
        }

        [[nodiscard]] const Material& get(const unsigned int wy, const unsigned int h) const {
            // Check static (absolute Y) layers first (exact match on layer_y)
            const auto staticIt = std::lower_bound(this->staticLayers.begin(), this->staticLayers.end(), wy,
                [](const StaticTerrainLayer& layer, const unsigned int val) {
                    return layer.layer_y < val;
                });

            if (staticIt != this->staticLayers.end() && staticIt->layer_y == wy) {
                return staticIt->mat;
            }

            // Otherwise fall back to relative (depth from surface h) layers
            const unsigned int depth = h - wy;
            const auto relIt = std::upper_bound(this->relativeLayers.begin(), this->relativeLayers.end(), depth,
                [](const unsigned int val, const RelativeTerrainLayer& layer) {
                    return val < layer.depth;
                });

            // Step back one to get the layer where depth <= current depth
            return std::prev(relIt)->mat;
        }
};

#endif
