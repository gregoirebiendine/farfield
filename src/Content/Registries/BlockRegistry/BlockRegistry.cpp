#include "BlockRegistry.h"

#include "Utils.h"

BlockRegistry::BlockRegistry()
{
    this->registerBlock({
        .registerNamespace = "core",
        .blockName = "air",
        .transparent = true,
        .hardness = 0.f,
        .rotation = RotationType::NONE,
        .blockFaces = {}
    });

    this->registerBlocksFromFile("core");
}

BlockId BlockRegistry::registerBlock(const BlockMeta& meta)
{
    // Prevent duplication
    auto it = this->nameToBlockId.find(meta.getFullName());
    if (it != this->nameToBlockId.end()) {
        return it->second; // already registered
    }

    // Enforce max ID range
    if (this->blocks.size() >= std::numeric_limits<BlockId>::max())
        throw std::runtime_error("BlockRegistry overflow. Farfield has reached its maximum block storage.");

    auto id = static_cast<BlockId>(blocks.size());

    this->blocks.push_back(meta);
    this->nameToBlockId.emplace(meta.getFullName(), id);

    return id;
}

void BlockRegistry::registerBlocksFromFile(const std::string& registerNamespace)
{
    const auto blocksFile = Files::getResourcesPath("/data/blocks/blocks.json");;

    std::ifstream file(blocksFile);
    json data = json::parse(file);

    if (data.is_null() || !data.contains("blocks") || data["blocks"].empty()) {
        file.close();
        throw std::runtime_error("[BlockRegistry] Loaded file isn't valid : " + blocksFile);
    }

    for (const auto& block : data["blocks"]) {
        if (!block.contains("textures") || block["textures"].empty()) {
            file.close();
            throw std::runtime_error("[BlockRegistry] Block definition requires an array of textures : " + block["name"].get<std::string>());
        }

        const std::vector<std::string> extractedTextures = block["textures"];
        BlockFaces blockFaces{};

        if (extractedTextures.size() == 1)
            blockFaces = uniformBlockFaces(extractedTextures[0]);
        else if (extractedTextures.size() == 6) {
            blockFaces = {
                {NORTH, extractedTextures[0]},
                {SOUTH, extractedTextures[1]},
                {WEST, extractedTextures[2]},
                {EAST, extractedTextures[3]},
                {UP, extractedTextures[4]},
                {DOWN, extractedTextures[5]},
            };
        }

        this->registerBlock({
            registerNamespace,
            block["name"].get<std::string>(),
            block["transparent"].get<bool>(),
            block["hardness"].get<float>(),
            block["rotation"].get<RotationType>(),
            blockFaces
        });
    }

    file.close();
}

void BlockRegistry::resolveTextures(const TextureRegistry& textureRegistry)
{
    for (auto& block : this->blocks) {
        for (int f = 0; f < 6; ++f) {
            const auto face = static_cast<MaterialFace>(f);
            block.faceTextureIds[f] = textureRegistry.getByName(block.getFaceTexture(face));
        }
    }
}

const BlockMeta& BlockRegistry::get(const BlockId id) const
{
    if (id >= this->blocks.size())
        throw std::out_of_range("[BlockRegistry::get] Out of range BlockID : " + std::to_string(id));
    return this->blocks[id];
}

BlockId BlockRegistry::getByName(const std::string& name) const
{
    if (!this->nameToBlockId.contains(name))
        return 0;
    return this->nameToBlockId.at(name);
}

bool BlockRegistry::isEqual(const BlockId id, const std::string& name) const
{
    if (id >= this->blocks.size())
        throw std::out_of_range("[BlockRegistry::isEqual] Out of range BlockID : " + std::to_string(id));
    return this->blocks[id].getFullName() == name;
}

bool BlockRegistry::isAir(const BlockId id) const
{
    return id == 0;
}

bool BlockRegistry::isAir(const Material& mat) const
{
    return this->isAir(mat.getBlockId());
}

bool BlockRegistry::isOpaque(const BlockId id) const
{
    return !this->isAir(id) && !this->get(id).transparent;
}

std::vector<BlockId> BlockRegistry::getAll() const
{
    std::vector<BlockId> allBlocks;

    allBlocks.reserve(this->nameToBlockId.size());
    for (const auto& id : this->nameToBlockId | std::views::values)
        allBlocks.push_back(id);
    return allBlocks;
}

// Statics
BlockFaces BlockRegistry::uniformBlockFaces(std::string texture)
{
    return {
        {NORTH, texture},
        {SOUTH, texture},
        {WEST, texture},
        {EAST, texture},
        {UP, texture},
        {DOWN, texture}
    };
}
