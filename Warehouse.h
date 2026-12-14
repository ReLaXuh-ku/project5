#pragma once

#include "Building.h"
#include "ResourceStorage.h"
#include "IResourceContainer.h"

class Warehouse : public Building, public IResourceContainer
{
private:
    friend class Game;
    ResourceStorage storage;

    int capacity_per_level;
    int health_upgrade_bonus;
    int armor_upgrade_bonus;

protected:
    void apply_upgrade_bonuses() override;

public:
    Warehouse(
        GameMediator& mediator,
        COORD position,
        int health,
        int armor,
        int level,
        BuildingState state,
        int initial_capacity,
        int capacity_per_level,
        int health_upgrade_bonus,
        int armor_upgrade_bonus,
        bool is_player
    );

    bool can_produce() const override;

    ResourceStorage& get_storage() override;
    const ResourceStorage& get_storage() const override;

    int get_free_capacity() const;
    int get_resource_amount(ResourceType type) const;

    int add_resource(ResourceType type, int amount);
    int remove_resource(ResourceType type, int amount);

    bool is_player_owner() const override;

};
