#pragma once

#include <memory>
#include <unordered_set>
#include <vector>

#include "Building.h"
#include "IResourceContainer.h"
#include "Observer.h"

class Warehouse;

class Base :
    public Building,
    public IResourceContainer,
    public Observer
{
private:
    friend class Game;
    ResourceStorage storage;

    std::vector<std::weak_ptr<Warehouse>> warehouses;

    std::unordered_set<int> registered_unit_ids;
    std::unordered_set<int> registered_building_ids;

    int capacity_per_level;

    int health_upgrade_bonus;
    int armor_upgrade_bonus;

    int max_buildings;
    int max_units;

    int buildings_per_level;
    int units_per_level;

    int current_buildings;
    int current_units;

    void transfer_resources(
        ResourceStorage& source,
        ResourceType resource
    );

protected:
    void apply_upgrade_bonuses() override;

public:
    Base(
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
        int initial_units,
        bool is_player
    );

    bool can_produce() const override;

    ResourceStorage& get_storage() override;
    const ResourceStorage& get_storage() const override;

    bool is_player_owner() const override;

    int get_free_capacity() const;
    int get_total_storage_free_capacity() const;
    int get_resource_amount(ResourceType type) const;

    int add_resource(ResourceType type, int amount);
    int remove_resource(ResourceType type, int amount);

    void add_warehouse(
        const std::shared_ptr<Warehouse>& warehouse
    );

    int distribute_resources(ResourceStorage& source);

    void on_game_event(const GameEvent& event) override;

    bool register_unit(int unit_id);

    bool has_building_capacity() const;
    bool has_unit_capacity() const;

    int get_current_buildings() const;
    int get_current_units() const;

    int get_max_buildings() const;
    int get_max_units() const;

    void increase_max_health_and_restore(int amount);
};
