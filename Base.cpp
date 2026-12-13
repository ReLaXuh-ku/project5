#include "Base.h"

#include <algorithm>
#include <limits>

#include "Warehouse.h"
#include "GameEvent.h"

namespace
{
    int safe_add(int value, int amount)
    {
        if (amount <= 0)
        {
            return value;
        }

        const long long result =
            static_cast<long long>(value) + amount;

        return static_cast<int>(
            (std::min)(
                result,
                static_cast<long long>(
                    std::numeric_limits<int>::max()
                    )
                )
            );
    }

}

Base::Base(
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
    int initial_max_buildings,
    int initial_max_units,
    int buildings_per_level,
    int units_per_level,
    int,
    bool is_player
)
    : Building(
        mediator,
        position,
        health,
        armor,
        BuildingType::base,
        level,
        state,
        is_player
    ),
    storage(initial_capacity > 0 ? initial_capacity : 0),
    warehouses(),
    registered_unit_ids(),
    registered_building_ids(),
    capacity_per_level(
        capacity_per_level > 0 ? capacity_per_level : 0
    ),
    health_upgrade_bonus(
        health_upgrade_bonus > 0 ? health_upgrade_bonus : 0
    ),
    armor_upgrade_bonus(
        armor_upgrade_bonus > 0 ? armor_upgrade_bonus : 0
    ),
    max_buildings(
        initial_max_buildings > 0 ? initial_max_buildings : 0
    ),
    max_units(
        initial_max_units > 0 ? initial_max_units : 0
    ),
    buildings_per_level(
        buildings_per_level > 0 ? buildings_per_level : 0
    ),
    units_per_level(
        units_per_level > 0 ? units_per_level : 0
    ),
    current_buildings(0),
    current_units(0)
{
}

void Base::apply_upgrade_bonuses()
{
    increase_max_health(health_upgrade_bonus);
    increase_armor(armor_upgrade_bonus);

    const int new_capacity = safe_add(
        storage.get_capacity(),
        capacity_per_level
    );

    storage.set_capacity(new_capacity);

    max_buildings = safe_add(
        max_buildings,
        buildings_per_level
    );

    max_units = safe_add(
        max_units,
        units_per_level
    );
}

bool Base::can_produce() const
{
    return false;
}

ResourceStorage& Base::get_storage()
{
    return storage;
}

const ResourceStorage& Base::get_storage() const
{
    return storage;
}

bool Base::is_player_owner() const
{
    return is_player_building();
}

int Base::get_free_capacity() const
{
    return storage.get_free_capacity();
}

int Base::get_total_storage_free_capacity() const
{
    if (!is_alive())
    {
        return 0;
    }

    int free_capacity = storage.get_free_capacity();
    for (const auto& weak_warehouse : warehouses)
    {
        const std::shared_ptr<Warehouse> warehouse = weak_warehouse.lock();
        if (warehouse != nullptr && warehouse->is_alive() &&
            warehouse->is_completed() &&
            warehouse->is_player_owner() == is_player_owner())
        {
            free_capacity = safe_add(
                free_capacity, warehouse->get_free_capacity());
        }
    }
    return free_capacity;
}

int Base::get_resource_amount(ResourceType type) const
{
    return storage.get_amount(type);
}

int Base::add_resource(ResourceType type, int amount)
{
    return storage.add_resource(type, amount);
}

int Base::remove_resource(ResourceType type, int amount)
{
    if (amount <= 0)
    {
        return 0;
    }

    if (!storage.remove_resource(type, amount))
    {
        return 0;
    }

    return amount;
}

void Base::add_warehouse(
    const std::shared_ptr<Warehouse>& warehouse
)
{
    if (warehouse == nullptr ||
        warehouse->is_player_owner() != is_player_owner())
    {
        return;
    }

    warehouses.erase(
        std::remove_if(
            warehouses.begin(),
            warehouses.end(),
            [](const std::weak_ptr<Warehouse>& weak_warehouse)
            {
                return weak_warehouse.expired();
            }
        ),
        warehouses.end()
    );

    for (const auto& weak_warehouse : warehouses)
    {
        std::shared_ptr<Warehouse> current =
            weak_warehouse.lock();

        if (current != nullptr &&
            current.get() == warehouse.get())
        {
            return;
        }
    }

    warehouses.push_back(warehouse);
}

void Base::transfer_resources(
    ResourceStorage& source,
    ResourceType resource
)
{
    // Deliver resources to the base first.
    source.transfer_to(
        storage,
        resource,
        source.get_amount(resource)
    );

    // Use warehouses if the base has no remaining capacity.
    for (auto iterator = warehouses.begin();
        iterator != warehouses.end();)
    {
        std::shared_ptr<Warehouse> warehouse =
            iterator->lock();

        if (warehouse == nullptr)
        {
            iterator = warehouses.erase(iterator);
            continue;
        }

        ++iterator;

        if (!warehouse->is_alive() ||
            !warehouse->is_completed() ||
            warehouse->is_player_owner() != is_player_owner())
        {
            continue;
        }

        source.transfer_to(
            warehouse->get_storage(),
            resource,
            source.get_amount(resource)
        );

        if (source.get_amount(resource) <= 0)
        {
            break;
        }
    }
}

int Base::distribute_resources(ResourceStorage& source)
{
    const int initial_amount = source.get_total_amount();

    transfer_resources(source, ResourceType::wood);
    transfer_resources(source, ResourceType::stone);

    return initial_amount - source.get_total_amount();
}

void Base::on_game_event(const GameEvent& event)
{
    if (!is_alive() ||
        event.is_player != is_player_owner())
    {
        return;
    }

    switch (event.type)
    {
    case EventType::unit_died:
    {
        if (event.unit_type.has_value() &&
            event.unit_id.has_value() &&
            registered_unit_ids.erase(event.unit_id.value()) > 0 &&
            current_units > 0)
        {
            --current_units;
        }

        break;
    }

    case EventType::building_construction_started:
    {
        if (!event.building_type.has_value() ||
            event.building_type.value() == BuildingType::base ||
            !event.building_id.has_value())
        {
            break;
        }

        if (event.building_id.value() > 0 &&
            registered_building_ids.insert(
                event.building_id.value()
            ).second)
        {
            current_buildings = safe_add(
                current_buildings,
                1
            );
        }

        break;
    }

    case EventType::building_destroyed:
    {
        if (!event.building_type.has_value() ||
            event.building_type.value() == BuildingType::base ||
            !event.building_id.has_value())
        {
            break;
        }

        if (registered_building_ids.erase(event.building_id.value()) > 0 &&
            current_buildings > 0)
        {
            --current_buildings;
        }

        break;
    }

    case EventType::gathering_completed:
    case EventType::gathering_cancelled:
    {
        std::shared_ptr<IResourceContainer> source =
            event.resource_source.lock();

        if (source == nullptr ||
            source->is_player_owner() != is_player_owner())
        {
            break;
        }

        distribute_resources(source->get_storage());

        break;
    }

    default:
        break;
    }
}

bool Base::register_unit(int unit_id)
{
    if (unit_id <= 0 ||
        !has_unit_capacity())
    {
        return false;
    }

    if (!registered_unit_ids.insert(unit_id).second)
    {
        return false;
    }

    current_units = safe_add(
        current_units,
        1
    );

    return true;
}

bool Base::has_building_capacity() const
{
    return is_completed() &&
        current_buildings >= 0 &&
        current_buildings < max_buildings;
}

bool Base::has_unit_capacity() const
{
    return is_completed() &&
        current_units >= 0 &&
        current_units < max_units;
}

int Base::get_current_buildings() const
{
    return current_buildings;
}

int Base::get_current_units() const
{
    return current_units;
}

int Base::get_max_buildings() const
{
    return max_buildings;
}

int Base::get_max_units() const
{
    return max_units;
}

void Base::increase_max_health_and_restore(int amount)
{
    if (!is_alive() || amount <= 0)
    {
        return;
    }

    health.increase_maximum(amount, true);
}
