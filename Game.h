#pragma once

#include <Windows.h>
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <unordered_map>
#include <vector>

#include "BuildingType.h"
#include "Field.h"
#include "GameMemento.h"
#include "GameMediator.h"
#include "LogMediator.h"
#include "ResearchType.h"
#include "ResourceCost.h"
#include "ResourceType.h"
#include "UnitType.h"

class Base;
class BaseFactory;
class Building;
class BuildingFactory;
class NeutralObject;
class Observer;
class Unit;
class UnitFactory;
class Worker;

class Game
{
private:
    friend class GameThread;
    friend class LoadCommand;
    friend int run_game_memento_tests();
    class EventRelay;

    struct MovementTask
    {
        COORD requested_target;
        COORD reachable_target;
        std::vector<COORD> route;
        std::size_t next_step;
        std::uint64_t generation;
    };

    GameMediator mediator;
    LogMediator log_mediator;
    Field field;
    std::array<std::shared_ptr<Base>, 2> bases;

    int next_object_id;

    std::unordered_map<int, std::weak_ptr<Unit>> units;
    std::unordered_map<int, std::weak_ptr<Building>> buildings;
    std::unordered_map<int, MovementTask> movement_tasks;
    std::unordered_map<int, std::uint64_t> movement_generations;

    std::unordered_map<UnitType, std::unique_ptr<UnitFactory>> unit_factories;
    std::unordered_map<BuildingType, std::unique_ptr<BuildingFactory>> building_factories;

    std::unique_ptr<BaseFactory> base_factory;
    std::shared_ptr<EventRelay> event_relay;

    static std::size_t side_index(bool is_player);

    int allocate_object_id();

    std::shared_ptr<Unit> find_unit(int unit_id) const;
    std::shared_ptr<Building> find_building(int building_id) const;
    std::shared_ptr<Base> find_base(bool is_player) const;
    std::shared_ptr<Base> find_base_for_building(
        const Building& building
    ) const;
    int get_available_storage_capacity(bool is_player) const;

    bool register_unit(
        const std::shared_ptr<Unit>& unit,
        const std::shared_ptr<Base>& owner_base
    );

    void handle_game_event(const GameEvent& event);
    void remove_unit_from_field(const GameEvent& event);
    void remove_building_from_field(const GameEvent& event);

    UnitFactory* get_unit_factory(UnitType type) const;
    BuildingFactory* get_building_factory(
        BuildingType type
    ) const;

public:
    Game();
    Game(int width, int height);
    ~Game();

    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;
    Game(Game&&) = delete;
    Game& operator=(Game&&) = delete;

    int create_base(COORD position, bool is_player);

    int create_unit(
        int producer_building_id,
        UnitType type,
        COORD spawn_position
    );

    bool move_unit(int unit_id, COORD target_position);
    std::vector<std::pair<int, std::uint64_t>> get_movement_snapshot() const;
    bool advance_unit_movement(
        int unit_id, std::uint64_t generation, std::string& notification);
    bool get_movement_target(int unit_id, COORD& target) const;
    bool attack(int attacker_id, int target_id);

    int build_building(
        BuildingType type,
        int worker_id,
        COORD position
    );

    bool upgrade_building(
        int building_id,
        int worker_id,
        const ResourceCost& cost,
        int required_work
    );

    bool advance_worker_task(int worker_id, int work_amount);

    bool start_gathering(
        int worker_id,
        ResourceType resource,
        COORD target
    );

    int collect_resource(
        int worker_id,
        ResourceType resource,
        int amount
    );

    bool cancel_worker_task(int worker_id);
    int distribute_resources(int worker_id);

    bool start_research(
        int laboratory_id,
        ResearchType type,
        int required_work
    );

    bool advance_research(int laboratory_id, int work_amount);

    bool heal(int hospital_id);
    bool interact_with_neutral_object(int unit_id);
    LogMediator& get_log_mediator();

    bool place_neutral_object(
        COORD position,
        std::unique_ptr<NeutralObject> object
    );

    bool subscribe_observer(const std::shared_ptr<Observer>& observer);
    void unsubscribe_observer(const Observer* observer);

    const Field& get_field() const;
    std::shared_ptr<Base> get_base(bool is_player) const;
    std::shared_ptr<Unit> get_unit(int unit_id) const;
    std::shared_ptr<Building> get_building(int building_id) const;
    std::vector<int> get_unit_ids() const;
    std::vector<int> get_building_ids() const;

private:
    // Called by GameThread at a tick boundary after staging and validation.
    GameMemento create_memento() const;
    void restore_memento(const GameMemento& memento);
};
