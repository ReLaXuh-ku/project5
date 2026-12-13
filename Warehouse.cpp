#include "Warehouse.h"

#include <algorithm>
#include <limits>

Warehouse::Warehouse(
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
)
    : Building(
        mediator,
        position,
        health,
        armor,
        BuildingType::warehouse,
        level,
        state,
        is_player
    ),
    storage(initial_capacity > 0 ? initial_capacity : 0),
    capacity_per_level(
        capacity_per_level > 0 ? capacity_per_level : 0
    ),
    health_upgrade_bonus(
        health_upgrade_bonus > 0 ? health_upgrade_bonus : 0
    ),
    armor_upgrade_bonus(
        armor_upgrade_bonus > 0 ? armor_upgrade_bonus : 0
    )
{
}

void Warehouse::apply_upgrade_bonuses()
{
    increase_max_health(health_upgrade_bonus);
    increase_armor(armor_upgrade_bonus);

    if (capacity_per_level <= 0)
    {
        return;
    }

    long long new_capacity =
        static_cast<long long>(storage.get_capacity()) +
        capacity_per_level;

    new_capacity = std::min(
        new_capacity,
        static_cast<long long>(std::numeric_limits<int>::max())
    );

    storage.set_capacity(static_cast<int>(new_capacity));
}

bool Warehouse::is_player_owner() const
{
    return is_player_building();
}

bool Warehouse::can_produce() const
{
    return false;
}

ResourceStorage& Warehouse::get_storage()
{
    return storage;
}

const ResourceStorage& Warehouse::get_storage() const
{
    return storage;
}

int Warehouse::get_free_capacity() const
{
    return storage.get_free_capacity();
}

int Warehouse::get_resource_amount(ResourceType type) const
{
    return storage.get_amount(type);
}

int Warehouse::add_resource(ResourceType type, int amount)
{
    return storage.add_resource(type, amount);
}

int Warehouse::remove_resource(ResourceType type, int amount)
{
    return storage.remove_resource(type, amount);
}
