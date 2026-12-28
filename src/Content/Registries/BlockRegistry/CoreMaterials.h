#ifndef FARFIELD_COREMATERIALS_H
#define FARFIELD_COREMATERIALS_H

#include "Material.h"
#include "PrefabRegistry.h"

struct CoreMaterials
{
    const Material bedrock;
    const Material stone;
    const Material dirt;
    const Material grass;
    const Material air;
    const Material oakLeaves;

    explicit CoreMaterials(const BlockRegistry& blockRegistry) :
        bedrock(Material::pack(blockRegistry.getByName("core:bedrock"), 0)),
        stone(Material::pack(blockRegistry.getByName("core:stone"), 0)),
        dirt(Material::pack(blockRegistry.getByName("core:dirt"), 0)),
        grass(Material::pack(blockRegistry.getByName("core:grass"), 0)),
        air(Material::pack(blockRegistry.getByName("core:air"), 0)),
        oakLeaves(Material::pack(blockRegistry.getByName("core:oak_leaves"), 0))
    {}
};

#endif
