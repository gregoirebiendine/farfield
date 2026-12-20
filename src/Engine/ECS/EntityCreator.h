#ifndef FARFIELD_FACTORY_H
#define FARFIELD_FACTORY_H

#include <string>

#include "IEntity.h"
#include "ISystem.h"
#include "World.h"
#include "Components/Camera.h"
#include "Components/CollisionBox.h"
#include "Components/Friction.h"
#include "Components/Gravity.h"
#include "Components/MeshRef.h"
#include "Components/Movements.h"
#include "Components/PlayerInput.h"
#include "Components/Inventory.h"

namespace ECS::InventoryUtils
{
    inline void equipHand(Handler& handler, const IEntity& entity, const ItemStack& stack)
    {
        handler.getComponent<Equipments>(entity).rightHand = stack;
    }
}

namespace ECS::Creator
{
    inline IEntity createPlayer(Handler& handler, const Registries& registries)
    {
        const auto& itemRegistry = registries.get<ItemRegistry>();
        // const auto mesh = world.getRegistries().get<MeshRegistry>().get("player");
        // const auto texture = world.getRegistries().get<TextureRegistry>().getByName("player");
        const auto player = handler.createEntity();

        handler.addComponent(player, Position{11.5f, 73.f, 11.5f});
        handler.addComponent(player, PreviousPosition{11.5f, 73.f, 11.5f});
        handler.addComponent(player, Velocity{});
        handler.addComponent(player, Rotation{});
        handler.addComponent(player, Camera{});
        handler.addComponent(player, PlayerInput{});
        handler.addComponent(player, Gravity{});
        handler.addComponent(player, Friction{});
        handler.addComponent(player, CollisionBox{{0.3f, 0.9f, 0.3f}});
        handler.addComponent(player, Hotbar{});
        handler.addComponent(player, InternalInventory{});
        handler.addComponent(player, Equipments{});
        // handler.addComponent(player, MeshRef{ mesh, texture });

        handler.getComponent<Hotbar>(player).items[0] = itemRegistry.createStack("core:iron_sword", 1);
        handler.getComponent<Hotbar>(player).items[1] = itemRegistry.createStack("core:iron_ingot", 9);

        return player;
    }

    inline IEntity createZombie(Handler& handler, const World& world)
    {
        const auto mesh = world.getRegistries().get<MeshRegistry>().get("zombie");
        const auto texture = world.getRegistries().get<TextureRegistry>().getByName("zombie");
        const auto zombie = handler.createEntity();

        handler.addComponent(zombie, Position{7.5f, 73.f, 7.5f});
        handler.addComponent(zombie, PreviousPosition{7.5f, 73.f, 7.5f});
        handler.addComponent(zombie, Rotation{});
        handler.addComponent(zombie, Velocity{});
        handler.addComponent(zombie, Gravity{});
        handler.addComponent(zombie, CollisionBox{{0.45f, 1.f, 0.3f}});
        handler.addComponent(zombie, Equipments{});
        handler.addComponent(zombie, MeshRef{ .mesh = mesh, .texId = texture });

        InventoryUtils::equipHand(handler, zombie, world.getRegistries().get<ItemRegistry>().createStack("core:iron_sword", 1));

        return zombie;
    }
}

#endif
