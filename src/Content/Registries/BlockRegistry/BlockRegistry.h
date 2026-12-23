#ifndef FARFIELD_BLOCKREGISTRY_H
#define FARFIELD_BLOCKREGISTRY_H

#include <array>
#include <fstream>
#include <memory>
#include <vector>
#include <unordered_map>
#include <map>
#include <vector>
#include <ranges>
#include <limits>

#include <json.hpp>

#include "Material.h"
#include "TextureRegistry.h"

using json = nlohmann::json;
using BlockFaces = std::map<MaterialFace, std::string>;

enum class RotationType : uint8_t {
    NONE,            // No rotation (dirt, stone, etc.)
    HORIZONTAL,      // Rotate on Y-axis only (furnace, chest)
    AXIS             // Rotate based on placement face (logs, pillars)
};

NLOHMANN_JSON_SERIALIZE_ENUM(RotationType, {
    {RotationType::NONE, "NONE"},
    {RotationType::HORIZONTAL, "HORIZONTAL"},
    {RotationType::AXIS, "AXIS"},
})

struct BlockMeta
{
    std::string registerNamespace; // "core" or "mod_name"
    std::string blockName; // "air", "dirt", "cobble", ...
    bool transparent;
    float hardness;
    RotationType rotation;
    BlockFaces blockFaces;
    std::array<TextureId, 6> faceTextureIds{};

    [[nodiscard]] std::string getFullName() const
    {
        return this->registerNamespace + ":" + this->blockName;
    }

    [[nodiscard]] std::string getNamespace() const
    {
        return this->registerNamespace;
    }

    [[nodiscard]] std::string getName() const
    {
        return this->blockName;
    }

    [[nodiscard]] std::string getFaceTexture(const MaterialFace& face) const
    {
        const auto it = this->blockFaces.find(face);

        if (it == this->blockFaces.end())
            return TextureRegistry::MISSING;
        return it->second;
    }

    [[nodiscard]] TextureId getFaceTextureId(const MaterialFace face) const
    {
        return this->faceTextureIds[face];
    }
};

class BlockRegistry
{
    std::vector<BlockMeta> blocks;
    std::unordered_map<std::string, BlockId> nameToBlockId;

    static BlockFaces uniformBlockFaces(std::string texture);

    public:
        BlockRegistry();

        BlockId registerBlock(const BlockMeta& meta);
        void registerBlocksFromFile(const std::string& registerNamespace);
        void resolveTextures(const TextureRegistry& textureRegistry);

        const BlockMeta& get(BlockId id) const;
        BlockId getByName(const std::string& name) const;
        bool isEqual(BlockId id, const std::string& name) const;
        bool isAir(BlockId id) const;
        bool isAir(const Material& mat) const;
        bool isOpaque(BlockId id) const;

        std::vector<BlockId> getAll() const;
};

#endif
