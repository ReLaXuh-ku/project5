#include "Game.h"
#include "GameMementoCodec.h"

#include <algorithm>
#include <array>
#include <limits>
#include <optional>
#include <utility>
#include <string>

#include "Barracks.h"
#include "Forest.h"
#include "Base.h"
#include "BaseFactory.h"
#include "Building.h"
#include "BuildingConstructionConfig.h"
#include "BuildingFactories.h"
#include "EventType.h"
#include "GameEvent.h"
#include "LogEvent.h"
#include "Hospital.h"
#include "PowerFountain.h"
#include "Rock.h"
#include "Swamp.h"
#include "Spy.h"
#include "TrainingCamp.h"
#include "Trap.h"
#include "TreasureChest.h"
#include "Laboratory.h"
#include "NeutralObject.h"
#include "PlayerUpgrades.h"
#include "ResourceStorage.h"
#include "ResourceGatheringConfig.h"
#include "Spy.h"
#include "Unit.h"
#include "UnitFactories.h"
#include "Warehouse.h"
#include "Worker.h"
#include "Bruiser.h"
#include "Soldier.h"
#include "Healer.h"
#include "Cannoneer.h"
#include "Samurai.h"

#include <stdexcept>

class Game::EventRelay : public Observer
{
private:
    Game& game;

public:
    explicit EventRelay(Game& game)
        : game(game)
    {
    }

    void on_game_event(const GameEvent& event) override
    {
        game.handle_game_event(event);
    }
};

namespace
{
    constexpr int invalid_object_id = 0;

    bool same_side(bool first_is_player, bool second_is_player)
    {
        return first_is_player == second_is_player;
    }

    bool is_gathering_task(WorkerTaskType task)
    {
        return task == WorkerTaskType::gathering_wood ||
            task == WorkerTaskType::gathering_stone;
    }

    void log_transferred_resources(LogMediator& mediator, int worker_id,
        int wood_before, int stone_before, const ResourceStorage& storage)
    {
        const int wood = wood_before - storage.get_amount(ResourceType::wood);
        const int stone = stone_before - storage.get_amount(ResourceType::stone);
        if (wood > 0) mediator.notify(LogEvent(LogLevel::info, LogSource::building,
            "Worker #" + std::to_string(worker_id) + " transferred " + std::to_string(wood) + " wood"));
        if (stone > 0) mediator.notify(LogEvent(LogLevel::info, LogSource::building,
            "Worker #" + std::to_string(worker_id) + " transferred " + std::to_string(stone) + " stone"));
    }
}

Game::Game()
    : Game(Field::default_width, Field::default_height)
{
}

Game::Game(int width, int height)
    : mediator(),
    field(width, height),
    bases(),
    next_object_id(1),
    units(),
    buildings(),
    movement_tasks(),
    movement_generations(),
    unit_factories(),
    building_factories(),
    base_factory(std::make_unique<BaseFactory>()),
    event_relay(std::make_shared<EventRelay>(*this))
{
    unit_factories.emplace(
        UnitType::bruiser,
        std::make_unique<BruiserFactory>()
    );
    unit_factories.emplace(
        UnitType::soldier,
        std::make_unique<SoldierFactory>()
    );
    unit_factories.emplace(
        UnitType::spy,
        std::make_unique<SpyFactory>()
    );
    unit_factories.emplace(
        UnitType::worker,
        std::make_unique<WorkerFactory>()
    );
    unit_factories.emplace(
        UnitType::healer,
        std::make_unique<HealerFactory>()
    );
    unit_factories.emplace(
        UnitType::cannoneer,
        std::make_unique<CannoneerFactory>()
    );
    unit_factories.emplace(
        UnitType::samurai,
        std::make_unique<SamuraiFactory>()
    );

    building_factories.emplace(
        BuildingType::barracks,
        std::make_unique<BarracksFactory>()
    );
    building_factories.emplace(
        BuildingType::warehouse,
        std::make_unique<WarehouseFactory>()
    );
    building_factories.emplace(
        BuildingType::hospital,
        std::make_unique<HospitalFactory>()
    );
    building_factories.emplace(
        BuildingType::laboratory,
        std::make_unique<LaboratoryFactory>()
    );

    mediator.subscribe(event_relay);
}

Game::~Game()
{
    if (event_relay != nullptr)
    {
        mediator.unsubscribe(event_relay.get());
        event_relay.reset();
    }
}

GameMemento Game::create_memento() const
{
    const auto to_position = [](COORD position)
    {
        return PositionData{ position.X, position.Y };
    };
    const auto to_storage = [](const ResourceStorage& storage)
    {
        return ResourceStorageData{
            storage.capacity, storage.wood_amount, storage.stone_amount
        };
    };

    GameMemento result;
    result.map.width = field.width;
    result.map.height = field.height;
    result.map.cells.reserve(static_cast<std::size_t>(field.width) * field.height);

    for (const std::vector<FieldCell>& row : field.grid)
    {
        for (const FieldCell& cell : row)
        {
            CellData cell_data;
            cell_data.position = to_position(cell.position);
            cell_data.terrain.position = cell_data.position;
            const Terrain* terrain = cell.terrain.terrain.get();
            if (terrain != nullptr)
            {
                cell_data.terrain.position = to_position(terrain->get_position());
                if (dynamic_cast<const Forest*>(terrain) != nullptr)
                    cell_data.terrain.type = TerrainTypeData::forest;
                else if (dynamic_cast<const Rock*>(terrain) != nullptr)
                    cell_data.terrain.type = TerrainTypeData::rock;
                else if (dynamic_cast<const Swamp*>(terrain) != nullptr)
                    cell_data.terrain.type = TerrainTypeData::swamp;
                else
                    throw std::logic_error("Unsupported terrain type in GameMemento");
            }

            if (cell.unit != nullptr)
                cell_data.unit_id = cell.unit->object_id;
            if (cell.building != nullptr)
                cell_data.building_id = cell.building->object_id;
            if (cell.neutral_object != nullptr)
            {
                NeutralObjectData neutral;
                neutral.position = to_position(cell.neutral_object->position);
                neutral.active = cell.neutral_object->active;
                const NeutralObject* object = cell.neutral_object.get();
                if (dynamic_cast<const TrainingCamp*>(object) != nullptr)
                    neutral.type = NeutralObjectTypeData::training_camp;
                else if (dynamic_cast<const Trap*>(object) != nullptr)
                    neutral.type = NeutralObjectTypeData::trap;
                else if (dynamic_cast<const TreasureChest*>(object) != nullptr)
                    neutral.type = NeutralObjectTypeData::treasure_chest;
                else if (dynamic_cast<const PowerFountain*>(object) != nullptr)
                    neutral.type = NeutralObjectTypeData::power_fountain;
                else
                    throw std::logic_error("Unsupported neutral object type in GameMemento");
                cell_data.has_neutral_object = true;
                cell_data.neutral_object = neutral;
            }
            result.map.cells.push_back(cell_data);
        }
    }

    for (int id : get_unit_ids())
    {
        const std::shared_ptr<Unit> unit = find_unit(id);
        if (unit == nullptr)
            continue;
        UnitData data;
        data.object_id = unit->object_id;
        data.type = unit->type;
        data.is_player = unit->is_player;
        data.position = to_position(unit->position);
        data.health = unit->health.get_health();
        data.maximum_health = unit->health.get_max_health();
        data.armor = unit->armor.get_armor();
        data.attack = unit->attack.get_damage();
        data.range = unit->range.get_range();
        data.speed = unit->speed.get_speed();
        data.death_logged = unit->death_logged;
        data.death_notified = unit->death_notified;
        if (const auto worker = std::dynamic_pointer_cast<Worker>(unit))
        {
            data.worker.carried_resources = to_storage(worker->carried_resources);
            data.worker.current_task = worker->current_task;
            data.worker.task_target = to_position(worker->task_target);
            data.worker.task_progress = worker->task_progress;
            data.worker.required_progress = worker->required_progress;
            data.worker.task_generation = worker->task_generation;
        }
        if (const auto spy = std::dynamic_pointer_cast<Spy>(unit))
            data.spy.stolen_resources = to_storage(spy->stolen_resources);
        result.units.push_back(data);
    }

    for (int id : get_building_ids())
    {
        const std::shared_ptr<Building> building = find_building(id);
        if (building == nullptr)
            continue;
        BuildingData data;
        data.object_id = building->object_id;
        data.type = building->type;
        data.is_player = building->is_player;
        data.position = to_position(building->position);
        data.health = building->health.get_health();
        data.maximum_health = building->health.get_max_health();
        data.armor = building->armor.get_armor();
        data.state = building->state;
        data.level = building->level;
        data.construction_progress = building->construction_progress;
        data.construction_required = building->construction_required;
        data.upgrade_progress = building->upgrade_progress;
        data.upgrade_required = building->upgrade_required;

        if (const auto base = std::dynamic_pointer_cast<Base>(building))
        {
            data.base.storage = to_storage(base->storage);
            data.base.capacity_per_level = base->capacity_per_level;
            data.base.health_upgrade_bonus = base->health_upgrade_bonus;
            data.base.armor_upgrade_bonus = base->armor_upgrade_bonus;
            data.base.max_buildings = base->max_buildings;
            data.base.max_units = base->max_units;
            data.base.buildings_per_level = base->buildings_per_level;
            data.base.units_per_level = base->units_per_level;
            data.base.current_buildings = base->current_buildings;
            data.base.current_units = base->current_units;
            for (const auto& weak : base->warehouses)
                if (const auto warehouse = weak.lock())
                    data.base.warehouse_ids.push_back(warehouse->get_object_id());
            data.base.registered_unit_ids.assign(base->registered_unit_ids.begin(), base->registered_unit_ids.end());
            data.base.registered_building_ids.assign(base->registered_building_ids.begin(), base->registered_building_ids.end());
            std::sort(data.base.warehouse_ids.begin(), data.base.warehouse_ids.end());
            std::sort(data.base.registered_unit_ids.begin(), data.base.registered_unit_ids.end());
            std::sort(data.base.registered_building_ids.begin(), data.base.registered_building_ids.end());
            if (base->is_player_building()) result.progress.player_base_id = base->object_id;
            else result.progress.enemy_base_id = base->object_id;
        }
        else if (const auto barracks = std::dynamic_pointer_cast<Barracks>(building))
        {
            data.barracks = { barracks->health_upgrade_bonus, barracks->armor_upgrade_bonus };
        }
        else if (const auto warehouse = std::dynamic_pointer_cast<Warehouse>(building))
        {
            data.warehouse.storage = to_storage(warehouse->storage);
            data.warehouse.capacity_per_level = warehouse->capacity_per_level;
            data.warehouse.health_upgrade_bonus = warehouse->health_upgrade_bonus;
            data.warehouse.armor_upgrade_bonus = warehouse->armor_upgrade_bonus;
        }
        else if (const auto hospital = std::dynamic_pointer_cast<Hospital>(building))
        {
            data.hospital = { hospital->hospital_power, hospital->hospital_power_upgrade_bonus,
                hospital->health_upgrade_bonus, hospital->armor_upgrade_bonus };
        }
        else if (const auto laboratory = std::dynamic_pointer_cast<Laboratory>(building))
        {
            data.laboratory.health_upgrade_bonus = laboratory->health_upgrade_bonus;
            data.laboratory.armor_upgrade_bonus = laboratory->armor_upgrade_bonus;
            data.laboratory.health_upgrade_researched = laboratory->health_upgrade_researched;
            data.laboratory.cannoneer_researched = laboratory->cannoneer_researched;
            data.laboratory.samurai_researched = laboratory->samurai_researched;
            data.laboratory.current_research = laboratory->current_research;
            data.laboratory.research_in_progress = laboratory->research_in_progress;
            data.laboratory.research_progress = laboratory->research_progress;
            data.laboratory.research_required = laboratory->research_required;
            data.laboratory.research_generation = laboratory->research_generation;
        }
        else
        {
            throw std::logic_error("Unsupported building type in GameMemento");
        }
        result.buildings.push_back(data);
    }

    result.progress.next_object_id = next_object_id;
    for (const auto& entry : movement_tasks)
    {
        MovementTaskData task;
        task.unit_id = entry.first;
        task.requested_target = to_position(entry.second.requested_target);
        task.reachable_target = to_position(entry.second.reachable_target);
        task.next_step = entry.second.next_step;
        task.generation = entry.second.generation;
        task.route.reserve(entry.second.route.size());
        for (COORD position : entry.second.route)
            task.route.push_back(to_position(position));
        result.progress.movement_tasks.push_back(std::move(task));
    }
    for (const auto& entry : movement_generations)
        result.progress.movement_generations.push_back({ entry.first, entry.second });
    std::sort(result.progress.movement_tasks.begin(), result.progress.movement_tasks.end(),
        [](const MovementTaskData& a, const MovementTaskData& b) { return a.unit_id < b.unit_id; });
    std::sort(result.progress.movement_generations.begin(), result.progress.movement_generations.end(),
        [](const MovementGenerationData& a, const MovementGenerationData& b) { return a.unit_id < b.unit_id; });
    return result;
}

void Game::restore_memento(const GameMemento& memento)
{
    GameMementoCodec::validate_structure(memento);

    const auto to_coord = [](const PositionData& position)
    {
        return COORD{ position.x, position.y };
    };
    const auto restore_storage = [](ResourceStorage& destination,
        const ResourceStorageData& source)
    {
        destination.capacity = source.capacity;
        destination.wood_amount = source.wood_amount;
        destination.stone_amount = source.stone_amount;
    };
    const auto restore_health_armor = [](Health& health, Armor& armor,
        int current, int maximum, int armor_value)
    {
        health.current_value = current;
        health.maximum_value = maximum;
        armor.value = armor_value;
    };

    Field staged_field(memento.map.width, memento.map.height);
    std::unordered_map<int, std::shared_ptr<Unit>> staged_units;
    std::unordered_map<int, std::shared_ptr<Building>> staged_buildings;
    std::unordered_map<int, std::weak_ptr<Unit>> staged_unit_registry;
    std::unordered_map<int, std::weak_ptr<Building>> staged_building_registry;
    std::array<std::shared_ptr<Base>, 2> staged_bases{};
    std::unordered_map<int, MovementTask> staged_movement_tasks;
    std::unordered_map<int, std::uint64_t> staged_movement_generations;

    staged_units.reserve(memento.units.size());
    staged_buildings.reserve(memento.buildings.size());
    staged_unit_registry.reserve(memento.units.size());
    staged_building_registry.reserve(memento.buildings.size());
    staged_movement_tasks.reserve(memento.progress.movement_tasks.size());
    staged_movement_generations.reserve(memento.progress.movement_generations.size());

    for (const CellData& cell_data : memento.map.cells)
    {
        const COORD position = to_coord(cell_data.position);
        std::unique_ptr<Terrain> terrain;
        switch (cell_data.terrain.type)
        {
        case TerrainTypeData::none: break;
        case TerrainTypeData::forest: terrain = std::make_unique<Forest>(position); break;
        case TerrainTypeData::rock: terrain = std::make_unique<Rock>(position); break;
        case TerrainTypeData::swamp: terrain = std::make_unique<Swamp>(position); break;
        default: throw std::runtime_error("Unsupported terrain type while restoring GameMemento");
        }
        staged_field.get_cell(position)->set_terrain(std::move(terrain));
    }

    for (const UnitData& data : memento.units)
    {
        const COORD position = to_coord(data.position);
        UnitFactory* factory = get_unit_factory(data.type);
        if (factory == nullptr)
            throw std::runtime_error("No unit factory for saved unit type");
        std::shared_ptr<Unit> unit = factory->create_unit(
            mediator, position, data.is_player, PlayerUpgrades{});
        if (unit == nullptr || unit->type != data.type)
            throw std::runtime_error("Unit factory produced an unexpected dynamic type");

        unit->object_id = data.object_id;
        unit->position = position;
        restore_health_armor(unit->health, unit->armor,
            data.health, data.maximum_health, data.armor);
        unit->attack.value = data.attack;
        unit->range.value = data.range;
        unit->speed.value = data.speed;
        unit->is_player = data.is_player;
        unit->death_logged = data.death_logged;
        unit->death_notified = data.death_notified;
        unit->terrain_armor_bonus = 0;

        if (auto worker = std::dynamic_pointer_cast<Worker>(unit))
        {
            restore_storage(worker->carried_resources, data.worker.carried_resources);
            worker->current_task = data.worker.current_task;
            worker->task_target = to_coord(data.worker.task_target);
            worker->task_progress = data.worker.task_progress;
            worker->required_progress = data.worker.required_progress;
            worker->task_generation = data.worker.task_generation;
        }
        else if (data.type == UnitType::worker)
            throw std::runtime_error("Worker factory returned the wrong dynamic type");

        if (auto spy = std::dynamic_pointer_cast<Spy>(unit))
            restore_storage(spy->stolen_resources, data.spy.stolen_resources);
        else if (data.type == UnitType::spy)
            throw std::runtime_error("Spy factory returned the wrong dynamic type");

        staged_units.emplace(data.object_id, std::move(unit));
    }

    for (const BuildingData& data : memento.buildings)
    {
        const COORD position = to_coord(data.position);
        std::shared_ptr<Building> building;
        if (data.type == BuildingType::base)
        {
            const BaseData& base_data = data.base;
            auto base = std::make_shared<Base>(mediator, position,
                data.maximum_health, data.armor, data.level, data.state,
                base_data.storage.capacity, base_data.capacity_per_level,
                base_data.health_upgrade_bonus, base_data.armor_upgrade_bonus,
                base_data.max_buildings, base_data.max_units,
                base_data.buildings_per_level, base_data.units_per_level,
                base_data.current_units, data.is_player);
            restore_storage(base->storage, base_data.storage);
            base->max_buildings = base_data.max_buildings;
            base->max_units = base_data.max_units;
            base->current_buildings = base_data.current_buildings;
            base->current_units = base_data.current_units;
            base->registered_unit_ids.insert(base_data.registered_unit_ids.begin(),
                base_data.registered_unit_ids.end());
            base->registered_building_ids.insert(base_data.registered_building_ids.begin(),
                base_data.registered_building_ids.end());
            building = std::move(base);
        }
        else
        {
            BuildingFactory* factory = get_building_factory(data.type);
            if (factory == nullptr)
                throw std::runtime_error("No building factory for saved building type");
            building = factory->create_building(mediator, position, data.is_player);
        }
        if (building == nullptr || building->type != data.type)
            throw std::runtime_error("Building factory produced an unexpected dynamic type");

        building->object_id = data.object_id;
        building->position = position;
        restore_health_armor(building->health, building->armor,
            data.health, data.maximum_health, data.armor);
        building->is_player = data.is_player;
        building->state = data.state;
        building->level = data.level;
        building->construction_progress = data.construction_progress;
        building->construction_required = data.construction_required;
        building->upgrade_progress = data.upgrade_progress;
        building->upgrade_required = data.upgrade_required;

        if (auto barracks = std::dynamic_pointer_cast<Barracks>(building))
        {
            barracks->health_upgrade_bonus = data.barracks.health_upgrade_bonus;
            barracks->armor_upgrade_bonus = data.barracks.armor_upgrade_bonus;
        }
        else if (auto warehouse = std::dynamic_pointer_cast<Warehouse>(building))
        {
            restore_storage(warehouse->storage, data.warehouse.storage);
            warehouse->capacity_per_level = data.warehouse.capacity_per_level;
            warehouse->health_upgrade_bonus = data.warehouse.health_upgrade_bonus;
            warehouse->armor_upgrade_bonus = data.warehouse.armor_upgrade_bonus;
        }
        else if (auto hospital = std::dynamic_pointer_cast<Hospital>(building))
        {
            hospital->hospital_power = data.hospital.hospital_power;
            hospital->hospital_power_upgrade_bonus = data.hospital.hospital_power_upgrade_bonus;
            hospital->health_upgrade_bonus = data.hospital.health_upgrade_bonus;
            hospital->armor_upgrade_bonus = data.hospital.armor_upgrade_bonus;
        }
        else if (auto laboratory = std::dynamic_pointer_cast<Laboratory>(building))
        {
            laboratory->health_upgrade_bonus = data.laboratory.health_upgrade_bonus;
            laboratory->armor_upgrade_bonus = data.laboratory.armor_upgrade_bonus;
            laboratory->health_upgrade_researched = data.laboratory.health_upgrade_researched;
            laboratory->cannoneer_researched = data.laboratory.cannoneer_researched;
            laboratory->samurai_researched = data.laboratory.samurai_researched;
            laboratory->current_research = data.laboratory.current_research;
            laboratory->research_in_progress = data.laboratory.research_in_progress;
            laboratory->research_progress = data.laboratory.research_progress;
            laboratory->research_required = data.laboratory.research_required;
            laboratory->research_generation = data.laboratory.research_generation;
        }
        else if (data.type != BuildingType::base)
            throw std::runtime_error("Building type has no matching concrete class");

        staged_buildings.emplace(data.object_id, std::move(building));
    }

    for (const CellData& cell_data : memento.map.cells)
    {
        const COORD position = to_coord(cell_data.position);
        if (cell_data.unit_id != 0 && !staged_field.place_unit(position, staged_units.at(cell_data.unit_id)))
            throw std::runtime_error("Could not place restored unit on its saved cell");
        if (cell_data.building_id != 0 && !staged_field.place_building(position, staged_buildings.at(cell_data.building_id)))
            throw std::runtime_error("Could not place restored building on its saved cell");
        if (cell_data.has_neutral_object)
        {
            std::unique_ptr<NeutralObject> object;
            switch (cell_data.neutral_object.type)
            {
            case NeutralObjectTypeData::training_camp: object = std::make_unique<TrainingCamp>(position); break;
            case NeutralObjectTypeData::trap: object = std::make_unique<Trap>(position); break;
            case NeutralObjectTypeData::treasure_chest: object = std::make_unique<TreasureChest>(position); break;
            case NeutralObjectTypeData::power_fountain: object = std::make_unique<PowerFountain>(position); break;
            default: throw std::runtime_error("Unsupported neutral object type while restoring GameMemento");
            }
            if (object->active != cell_data.neutral_object.active ||
                !staged_field.place_neutral_object(position, std::move(object)))
                throw std::runtime_error("Could not restore neutral object state");
        }
    }

    for (const BuildingData& data : memento.buildings)
    {
        if (data.type != BuildingType::base) continue;
        auto base = std::dynamic_pointer_cast<Base>(staged_buildings.at(data.object_id));
        if (!base) throw std::runtime_error("Base factory produced the wrong dynamic type");
        staged_bases[side_index(data.is_player)] = base;
        for (const int warehouse_id : data.base.warehouse_ids)
        {
            auto warehouse = std::dynamic_pointer_cast<Warehouse>(staged_buildings.at(warehouse_id));
            if (!warehouse) throw std::runtime_error("Base warehouse reference has the wrong type");
            base->add_warehouse(warehouse);
        }
    }
    if ((memento.progress.player_base_id != 0 &&
            (!staged_bases[side_index(true)] || staged_bases[side_index(true)]->object_id != memento.progress.player_base_id)) ||
        (memento.progress.enemy_base_id != 0 &&
            (!staged_bases[side_index(false)] || staged_bases[side_index(false)]->object_id != memento.progress.enemy_base_id)))
        throw std::runtime_error("Restored base IDs do not match game progress");

    for (const auto& entry : staged_units) staged_unit_registry.emplace(entry.first, entry.second);
    for (const auto& entry : staged_buildings) staged_building_registry.emplace(entry.first, entry.second);

    for (const MovementGenerationData& generation : memento.progress.movement_generations)
        staged_movement_generations.emplace(generation.unit_id, generation.generation);
    for (const MovementTaskData& data : memento.progress.movement_tasks)
    {
        const auto unit_it = staged_units.find(data.unit_id);
        if (unit_it == staged_units.end())
            throw std::runtime_error("Movement task references a missing unit");
        MovementTask task;
        task.requested_target = to_coord(data.requested_target);
        task.reachable_target = to_coord(data.reachable_target);
        task.next_step = static_cast<std::size_t>(data.next_step);
        task.generation = data.generation;
        task.route.reserve(data.route.size());
        for (const PositionData& position : data.route) task.route.push_back(to_coord(position));
        if (task.next_step >= task.route.size())
            throw std::runtime_error("Active movement task has no remaining route");
        COORD from = unit_it->second->position;
        for (std::size_t i = task.next_step; i < task.route.size(); ++i)
        {
            const COORD to = task.route[i];
            const FieldCell* from_cell = staged_field.get_cell(from);
            const FieldCell* to_cell = staged_field.get_cell(to);
            if (from_cell == nullptr || to_cell == nullptr ||
                !from_cell->terrain.can_leave(*unit_it->second) ||
                !to_cell->can_place_unit() || !to_cell->terrain.can_enter(*unit_it->second))
                throw std::runtime_error("Saved movement route is blocked on the restored map");
            from = to;
        }
        staged_movement_tasks.emplace(data.unit_id, std::move(task));
    }

    std::vector<const Observer*> old_base_observers;
    for (const auto& base : bases) if (base) old_base_observers.push_back(base.get());
    std::vector<std::shared_ptr<Observer>> new_base_observers;
    for (const auto& base : staged_bases) if (base) new_base_observers.push_back(base);

    // This is the only commit operation that can allocate; it has strong exception safety.
    mediator.replace_observers(old_base_observers, new_base_observers);
    static_assert(noexcept(field = std::move(staged_field)), "Field commit must be noexcept");
    field = std::move(staged_field);
    units.swap(staged_unit_registry);
    buildings.swap(staged_building_registry);
    bases.swap(staged_bases);
    movement_tasks.swap(staged_movement_tasks);
    movement_generations.swap(staged_movement_generations);
    next_object_id = memento.progress.next_object_id;
}

std::size_t Game::side_index(bool is_player)
{
    return is_player ? 1U : 0U;
}

int Game::allocate_object_id()
{
    if (next_object_id <= 0)
    {
        return invalid_object_id;
    }

    const int object_id = next_object_id;

    if (next_object_id == (std::numeric_limits<int>::max)())
    {
        next_object_id = invalid_object_id;
    }
    else
    {
        ++next_object_id;
    }

    return object_id;
}

std::shared_ptr<Unit> Game::find_unit(int unit_id) const
{
    const auto iterator = units.find(unit_id);

    if (iterator == units.end())
    {
        return nullptr;
    }

    return iterator->second.lock();
}

std::shared_ptr<Building> Game::find_building(int building_id) const
{
    const auto iterator = buildings.find(building_id);

    if (iterator == buildings.end())
    {
        return nullptr;
    }

    return iterator->second.lock();
}

std::shared_ptr<Base> Game::find_base(bool is_player) const
{
    return bases[side_index(is_player)];
}

std::shared_ptr<Base> Game::find_base_for_building(
    const Building& building
) const
{
    return find_base(building.is_player_building());
}

int Game::get_available_storage_capacity(bool is_player) const
{
    const std::shared_ptr<Base> base = find_base(is_player);
    if (base == nullptr)
    {
        return 0;
    }

    const long long free_capacity = base->get_total_storage_free_capacity();
    long long carried_amount = 0;
    for (int unit_id : get_unit_ids())
    {
        const std::shared_ptr<Worker> worker =
            std::dynamic_pointer_cast<Worker>(get_unit(unit_id));
        if (worker != nullptr && worker->is_alive() &&
            worker->is_player_unit() == is_player)
        {
            carried_amount += worker->get_total_carried_amount();
        }
    }

    return static_cast<int>((std::max)(
        0LL, free_capacity - carried_amount));
}

bool Game::register_unit(
    const std::shared_ptr<Unit>& unit,
    const std::shared_ptr<Base>& owner_base
)
{
    if (unit == nullptr ||
        owner_base == nullptr ||
        unit->object_id != invalid_object_id)
    {
        return false;
    }

    const int object_id = allocate_object_id();

    if (object_id == invalid_object_id)
    {
        return false;
    }

    unit->object_id = object_id;

    if (!owner_base->register_unit(object_id))
    {
        unit->object_id = invalid_object_id;
        return false;
    }

    units.emplace(object_id, unit);

    log_mediator.notify(LogEvent(LogLevel::info, LogSource::unit,
        "Created " + std::to_string(static_cast<int>(unit->get_type())) + " unit #" + std::to_string(object_id)));

    GameEvent event(
        EventType::unit_created,
        unit->get_type(),
        unit->is_player_unit(),
        unit->get_position(),
        object_id
    );
    mediator.notify(event);

    return true;
}

void Game::handle_game_event(const GameEvent& event)
{
    if (event.type == EventType::unit_died && event.unit_id.has_value())
    {
        remove_unit_from_field(event);
        return;
    }

    if (event.type == EventType::building_destroyed &&
        event.building_id.has_value())
    {
        remove_building_from_field(event);
    }
}

void Game::remove_unit_from_field(const GameEvent& event)
{
    if (!event.unit_id.has_value())
    {
        return;
    }

    std::shared_ptr<Unit> unit = find_unit(event.unit_id.value());
    FieldCell* cell = field.get_cell(event.position);

    if (unit != nullptr &&
        cell != nullptr &&
        cell->get_unit() != nullptr &&
        cell->get_unit().get() == unit.get() &&
        cell->get_unit()->get_object_id() == event.unit_id.value())
    {
        cell->remove_unit();
    }

    movement_tasks.erase(event.unit_id.value());
    units.erase(event.unit_id.value());
}

void Game::remove_building_from_field(const GameEvent& event)
{
    if (!event.building_id.has_value())
    {
        return;
    }

    std::shared_ptr<Building> building =
        find_building(event.building_id.value());
    FieldCell* cell = field.get_cell(event.position);

    if (building != nullptr &&
        cell != nullptr &&
        cell->get_building() != nullptr &&
        cell->get_building().get() == building.get() &&
        cell->get_building()->get_object_id() == event.building_id.value())
    {
        cell->remove_building();
    }

    if (building != nullptr && building->get_type() == BuildingType::base)
    {
        bases[side_index(building->is_player_building())].reset();
    }

    buildings.erase(event.building_id.value());
}

UnitFactory* Game::get_unit_factory(UnitType type) const
{
    const auto iterator = unit_factories.find(type);
    return iterator == unit_factories.end() ? nullptr : iterator->second.get();
}

BuildingFactory* Game::get_building_factory(BuildingType type) const
{
    const auto iterator = building_factories.find(type);
    return iterator == building_factories.end()
        ? nullptr
        : iterator->second.get();
}

int Game::create_base(COORD position, bool is_player)
{
    const std::size_t owner_index = side_index(is_player);

    if (bases[owner_index] != nullptr ||
        !field.is_valid_position(position))
    {
        return invalid_object_id;
    }

    FieldCell* base_cell = field.get_cell(position);

    if (base_cell == nullptr || !base_cell->can_place_building())
    {
        return invalid_object_id;
    }

    std::shared_ptr<Base> new_base =
        base_factory->create_base(mediator, position, is_player);

    if (new_base == nullptr ||
        !field.place_building(position, new_base))
    {
        if (new_base != nullptr)
        {
            mediator.unsubscribe(new_base.get());
        }
        return invalid_object_id;
    }

    const int base_id = allocate_object_id();

    if (base_id == invalid_object_id)
    {
        base_cell->remove_building();
        mediator.unsubscribe(new_base.get());
        return invalid_object_id;
    }

    new_base->object_id = base_id;
    bases[owner_index] = new_base;
    buildings.emplace(base_id, new_base);

    const std::array<COORD, 4> directions =
    {
        COORD{ -1, 0 },
        COORD{ 1, 0 },
        COORD{ 0, -1 },
        COORD{ 0, 1 }
    };

    std::array<UnitType, 2> initial_types =
    {
        UnitType::bruiser,
        UnitType::worker
    };
    std::array<COORD, 2> spawn_positions{};
    std::size_t found_positions = 0;

    for (const COORD& direction : directions)
    {
        const int x = static_cast<int>(position.X) + direction.X;
        const int y = static_cast<int>(position.Y) + direction.Y;
        const COORD candidate =
        {
            static_cast<SHORT>(x),
            static_cast<SHORT>(y)
        };

        if (!field.is_valid_position(candidate))
        {
            continue;
        }

        FieldCell* cell = field.get_cell(candidate);

        if (cell == nullptr || !cell->can_place_unit())
        {
            continue;
        }

        UnitFactory* factory = get_unit_factory(initial_types[found_positions]);
        if (factory == nullptr)
        {
            break;
        }

        PlayerUpgrades upgrades;
        std::shared_ptr<Unit> probe = factory->create_unit(
            mediator,
            candidate,
            is_player,
            upgrades
        );

        if (probe == nullptr || !cell->get_terrain().can_enter(*probe))
        {
            continue;
        }

        spawn_positions[found_positions] = candidate;
        ++found_positions;

        if (found_positions == initial_types.size())
        {
            break;
        }
    }

    if (found_positions != initial_types.size())
    {
        base_cell->remove_building();
        buildings.erase(base_id);
        bases[owner_index].reset();
        mediator.unsubscribe(new_base.get());
        return invalid_object_id;
    }

    std::vector<std::shared_ptr<Unit>> created_units;

    for (std::size_t index = 0; index < initial_types.size(); ++index)
    {
        UnitFactory* factory = get_unit_factory(initial_types[index]);
        PlayerUpgrades upgrades;

        std::shared_ptr<Unit> unit = factory->create_unit(
            mediator,
            spawn_positions[index],
            is_player,
            upgrades
        );

        if (unit == nullptr ||
            !field.place_unit(spawn_positions[index], unit) ||
            !register_unit(unit, new_base))
        {
            FieldCell* failed_cell = field.get_cell(spawn_positions[index]);
            if (failed_cell != nullptr && failed_cell->get_unit() == unit)
            {
                failed_cell->remove_unit();
            }

            for (const std::shared_ptr<Unit>& created_unit : created_units)
            {
                FieldCell* created_cell =
                    field.get_cell(created_unit->get_position());
                if (created_cell != nullptr &&
                    created_cell->get_unit() == created_unit)
                {
                    created_cell->remove_unit();
                }
                units.erase(created_unit->get_object_id());
            }

            base_cell->remove_building();
            buildings.erase(base_id);
            bases[owner_index].reset();
            mediator.unsubscribe(new_base.get());
            return invalid_object_id;
        }

        created_units.push_back(unit);
    }

    log_mediator.notify(LogEvent(LogLevel::info, LogSource::building,
        "Created " + std::string(is_player ? "player" : "enemy") +
        " base #" + std::to_string(base_id)));

    return base_id;
}

int Game::create_unit(
    int producer_building_id,
    UnitType type,
    COORD spawn_position
)
{
    std::shared_ptr<Building> producer = find_building(producer_building_id);

    if (producer == nullptr ||
        !producer->is_alive() ||
        !producer->is_completed() ||
        !field.is_valid_position(spawn_position))
    {
        return invalid_object_id;
    }

    std::shared_ptr<Base> owner_base = find_base_for_building(*producer);

    if (owner_base == nullptr || !owner_base->has_unit_capacity())
    {
        return invalid_object_id;
    }

    bool can_produce_type = false;
    if (auto barracks = std::dynamic_pointer_cast<Barracks>(producer))
    {
        can_produce_type = barracks->can_produce_unit(type);
    }
    else if (auto laboratory =
        std::dynamic_pointer_cast<Laboratory>(producer))
    {
        can_produce_type = laboratory->can_produce_unit(type);
    }

    if (!can_produce_type)
    {
        return invalid_object_id;
    }

    UnitFactory* factory = get_unit_factory(type);
    FieldCell* cell = field.get_cell(spawn_position);

    if (factory == nullptr ||
        cell == nullptr ||
        !cell->can_place_unit())
    {
        return invalid_object_id;
    }

    PlayerUpgrades upgrades;
    for (const auto& entry : buildings)
    {
        std::shared_ptr<Building> owned_building = entry.second.lock();
        std::shared_ptr<Laboratory> laboratory =
            std::dynamic_pointer_cast<Laboratory>(owned_building);
        if (laboratory != nullptr &&
            laboratory->is_alive() &&
            same_side(
                laboratory->is_player_building(),
                producer->is_player_building()
            ))
        {
            upgrades.unit_health_bonus = (std::max)(
                upgrades.unit_health_bonus,
                laboratory->get_unit_health_bonus()
            );
        }
    }

    std::shared_ptr<Unit> unit = factory->create_unit(
        mediator,
        spawn_position,
        producer->is_player_building(),
        upgrades
    );

    if (unit == nullptr ||
        !cell->get_terrain().can_enter(*unit) ||
        !field.place_unit(spawn_position, unit))
    {
        return invalid_object_id;
    }

    if (!register_unit(unit, owner_base))
    {
        cell->remove_unit();
        return invalid_object_id;
    }

    log_mediator.notify(LogEvent(LogLevel::info, LogSource::building,
        "Building #" + std::to_string(producer_building_id) +
        " produced unit #" + std::to_string(unit->get_object_id())));

    return unit->get_object_id();
}

bool Game::move_unit(int unit_id, COORD target_position)
{
    std::shared_ptr<Unit> unit = find_unit(unit_id);
    if (unit == nullptr || !unit->is_alive())
    {
        log_mediator.notify(LogEvent(LogLevel::error, LogSource::unit,
            "Cannot move unit #" + std::to_string(unit_id) +
            ": unit is unavailable."));
        return false;
    }

    std::vector<COORD> route;
    COORD reachable_target{};
    if (!field.find_route(unit->get_position(), target_position, *unit,
        route, reachable_target))
    {
        log_mediator.notify(LogEvent(LogLevel::error, LogSource::unit,
            "Cannot move unit #" + std::to_string(unit_id) +
            ": no reachable cell advances toward the target."));
        return false;
    }

    std::uint64_t& generation = movement_generations[unit_id];
    ++generation;
    if (generation == 0)
    {
        ++generation;
    }
    movement_tasks[unit_id] = MovementTask{
        target_position, reachable_target, std::move(route), 0, generation
    };

    std::string message = "Unit #" + std::to_string(unit_id) +
        " started moving toward (" + std::to_string(target_position.X) + "," +
        std::to_string(target_position.Y) + ")";
    if (reachable_target.X != target_position.X ||
        reachable_target.Y != target_position.Y)
    {
        message += "; closest reachable destination is (" +
            std::to_string(reachable_target.X) + "," +
            std::to_string(reachable_target.Y) + ")";
    }
    log_mediator.notify(LogEvent(LogLevel::info, LogSource::unit, message));
    return true;
}

std::vector<std::pair<int, std::uint64_t>> Game::get_movement_snapshot() const
{
    std::vector<std::pair<int, std::uint64_t>> snapshot;
    snapshot.reserve(movement_tasks.size());
    for (const auto& entry : movement_tasks)
    {
        snapshot.emplace_back(entry.first, entry.second.generation);
    }
    std::sort(snapshot.begin(), snapshot.end());
    return snapshot;
}

bool Game::advance_unit_movement(
    int unit_id, std::uint64_t generation, std::string& notification)
{
    auto task_iterator = movement_tasks.find(unit_id);
    std::shared_ptr<Unit> unit = find_unit(unit_id);
    if (task_iterator == movement_tasks.end() || unit == nullptr ||
        !unit->is_alive() || task_iterator->second.generation != generation)
    {
        return false;
    }

    MovementTask& task = task_iterator->second;
    int remaining_steps = unit->get_speed_value();
    if (remaining_steps <= 0)
    {
        return false;
    }
    bool moved = false;
    while (remaining_steps > 0)
    {
        if (task.next_step >= task.route.size())
        {
            const bool exact_target = task.reachable_target.X == task.requested_target.X &&
                task.reachable_target.Y == task.requested_target.Y;
            notification = "Unit #" + std::to_string(unit_id) +
                (exact_target ? " reached its destination." :
                    " stopped at the closest reachable destination.");
            log_mediator.notify(LogEvent(LogLevel::info, LogSource::unit,
                notification));
            movement_tasks.erase(task_iterator);
            return true;
        }

        const COORD next_position = task.route[task.next_step];
        if (!field.can_move_unit_to(unit->get_position(), next_position, *unit))
        {
            std::vector<COORD> new_route;
            COORD new_reachable_target{};
            if (!field.find_route(unit->get_position(), task.requested_target,
                *unit, new_route, new_reachable_target))
            {
                notification = "Unit #" + std::to_string(unit_id) +
                    " stopped: no route to a reachable destination remains.";
                log_mediator.notify(LogEvent(LogLevel::error, LogSource::unit,
                    notification));
                movement_tasks.erase(task_iterator);
                return true;
            }
            task.route = std::move(new_route);
            task.reachable_target = new_reachable_target;
            task.next_step = 0;
            continue;
        }

        if (!field.move_unit_one_step(unit->get_position(), next_position))
        {
            notification = "Unit #" + std::to_string(unit_id) +
                " stopped because the next cell became unavailable.";
            log_mediator.notify(LogEvent(LogLevel::error, LogSource::unit,
                notification));
            movement_tasks.erase(task_iterator);
            return true;
        }
        ++task.next_step;
        --remaining_steps;
        moved = true;
        if (task.next_step >= task.route.size())
        {
            const bool exact_target = task.reachable_target.X == task.requested_target.X &&
                task.reachable_target.Y == task.requested_target.Y;
            notification = "Unit #" + std::to_string(unit_id) +
                (exact_target ? " reached its destination." :
                    " stopped at the closest reachable destination.");
            log_mediator.notify(LogEvent(LogLevel::info, LogSource::unit,
                notification));
            movement_tasks.erase(task_iterator);
            return true;
        }
    }
    return moved;
}

bool Game::get_movement_target(int unit_id, COORD& target) const
{
    const auto iterator = movement_tasks.find(unit_id);
    if (iterator == movement_tasks.end())
    {
        return false;
    }
    target = iterator->second.requested_target;
    return true;
}

bool Game::attack(int attacker_id, int target_id)
{
    std::shared_ptr<Unit> attacker = find_unit(attacker_id);

    if (attacker == nullptr || !attacker->is_alive())
    {
        return false;
    }

    std::shared_ptr<Unit> target_unit = find_unit(target_id);
    std::shared_ptr<Building> target_building = nullptr;
    ICombatTarget* target = nullptr;
    bool target_is_player = false;

    if (target_unit != nullptr)
    {
        target = target_unit.get();
        target_is_player = target_unit->is_player_unit();
    }
    else
    {
        target_building = find_building(target_id);
        if (target_building != nullptr)
        {
            target = target_building.get();
            target_is_player = target_building->is_player_building();
        }
    }

    if (target == nullptr ||
        target->get_health_value() <= 0 ||
        same_side(attacker->is_player_unit(), target_is_player) ||
        !attacker->can_attack(target->get_position()))
    {
        return false;
    }

    if (auto spy = std::dynamic_pointer_cast<Spy>(attacker))
    {
        if (dynamic_cast<IResourceContainer*>(target) == nullptr)
        {
            return false;
        }

        return spy->steal_resources(*target) > 0;
    }

    if (attacker->get_type() == UnitType::worker ||
        attacker->get_type() == UnitType::healer ||
        attacker->get_attack_value() <= 0)
    {
        return false;
    }

    const int before = target->get_health_value();
    attacker->execute_action(*target);
    const int damage = (std::max)(0, before - target->get_health_value());
    log_mediator.notify(LogEvent(LogLevel::info, LogSource::combat,
        "Unit #" + std::to_string(attacker_id) + " attacked target #" + std::to_string(target_id) + "; damage=" + std::to_string(damage)));
    if (target->get_health_value() == 0)
    {
        log_mediator.notify(LogEvent(LogLevel::info,
            target_unit != nullptr ? LogSource::unit : LogSource::building,
            "Target #" + std::to_string(target_id) + " was destroyed"));
    }

    if (target_unit != nullptr && !target_unit->is_alive())
    {
        GameEvent event(
            EventType::unit_killed,
            target_unit->get_type(),
            target_unit->is_player_unit(),
            target_unit->get_position(),
            target_unit->get_object_id(),
            attacker->get_type(),
            attacker->is_player_unit(),
            attacker->get_object_id()
        );
        mediator.notify(event);
    }

    return true;
}

int Game::build_building(
    BuildingType type,
    int worker_id,
    COORD position
)
{
    std::shared_ptr<Unit> worker_unit = find_unit(worker_id);
    std::shared_ptr<Worker> worker =
        std::dynamic_pointer_cast<Worker>(worker_unit);

    BuildingConstructionParameters parameters{};
    if (worker == nullptr || !worker->is_alive() || worker->is_busy() ||
        !field.is_valid_position(position) ||
        !get_building_construction_parameters(type, parameters))
    {
        return invalid_object_id;
    }

    std::shared_ptr<Base> owner_base = find_base(worker->is_player_unit());
    FieldCell* cell = field.get_cell(position);
    if (owner_base == nullptr || cell == nullptr)
    {
        return invalid_object_id;
    }

    if (cell->get_building() != nullptr)
    {
        const std::shared_ptr<Building> existing = cell->get_building();
        if (!existing->is_alive() ||
            existing->get_state() != BuildingState::under_construction ||
            existing->get_type() != type ||
            !same_side(existing->is_player_building(), worker->is_player_unit()) ||
            existing->get_construction_required() != parameters.duration_ticks)
        {
            return invalid_object_id;
        }

        for (int existing_worker_id : get_unit_ids())
        {
            const std::shared_ptr<Worker> assigned_worker =
                std::dynamic_pointer_cast<Worker>(get_unit(existing_worker_id));
            if (assigned_worker != nullptr && assigned_worker->is_alive() &&
                assigned_worker->is_busy() &&
                assigned_worker->get_current_task() == WorkerTaskType::building &&
                assigned_worker->get_task_target().X == position.X &&
                assigned_worker->get_task_target().Y == position.Y)
            {
                return invalid_object_id;
            }
        }

        return worker->start_building(position)
            ? existing->get_object_id() : invalid_object_id;
    }

    BuildingFactory* factory = get_building_factory(type);
    const ResourceCost cost(parameters.wood_cost, parameters.stone_cost);
    if (!owner_base->has_building_capacity() ||
        !cell->can_place_building() ||
        factory == nullptr ||
        !cost.can_pay(owner_base->get_storage()))
    {
        return invalid_object_id;
    }

    std::shared_ptr<Building> building = factory->create_building(
        mediator,
        position,
        worker->is_player_unit()
    );

    if (building == nullptr || !worker->start_building(position))
    {
        return invalid_object_id;
    }

    const int wood_paid = cost.get_wood_cost();
    const int stone_paid = cost.get_stone_cost();

    if (!cost.try_pay(owner_base->get_storage()))
    {
        worker->cancel_task();
        return invalid_object_id;
    }

    if (!field.place_building(position, building))
    {
        worker->cancel_task();
        owner_base->add_resource(ResourceType::wood, wood_paid);
        owner_base->add_resource(ResourceType::stone, stone_paid);
        return invalid_object_id;
    }

    const int building_id = allocate_object_id();

    if (building_id == invalid_object_id)
    {
        cell->remove_building();
        worker->cancel_task();
        owner_base->add_resource(ResourceType::wood, wood_paid);
        owner_base->add_resource(ResourceType::stone, stone_paid);
        return invalid_object_id;
    }

    building->object_id = building_id;

    if (!building->start_construction(parameters.duration_ticks))
    {
        cell->remove_building();
        worker->cancel_task();
        owner_base->add_resource(ResourceType::wood, wood_paid);
        owner_base->add_resource(ResourceType::stone, stone_paid);
        return invalid_object_id;
    }

    buildings.emplace(building_id, building);
    log_mediator.notify(LogEvent(LogLevel::info, LogSource::building,
        "Construction started for building #" + std::to_string(building_id)));

    if (type == BuildingType::warehouse)
    {
        owner_base->add_warehouse(
            std::dynamic_pointer_cast<Warehouse>(building)
        );
    }

    return building_id;
}

bool Game::upgrade_building(
    int building_id,
    int worker_id,
    const ResourceCost& cost,
    int required_work
)
{
    std::shared_ptr<Building> building = find_building(building_id);
    std::shared_ptr<Worker> worker =
        std::dynamic_pointer_cast<Worker>(find_unit(worker_id));

    if (building == nullptr ||
        worker == nullptr ||
        !building->is_alive() ||
        !worker->is_alive() ||
        worker->is_busy() ||
        !same_side(
            building->is_player_building(),
            worker->is_player_unit()
        ) ||
        required_work <= 0)
    {
        return false;
    }

    std::shared_ptr<Base> owner_base =
        find_base_for_building(*building);

    if (owner_base == nullptr ||
        !cost.can_pay(owner_base->get_storage()))
    {
        return false;
    }

    const int wood_paid = cost.get_wood_cost();
    const int stone_paid = cost.get_stone_cost();
    const COORD target = building->get_position();

    if (!worker->start_upgrading(target, required_work))
    {
        return false;
    }

    if (!cost.try_pay(owner_base->get_storage()))
    {
        worker->cancel_task();
        return false;
    }

    if (!building->start_upgrade(required_work))
    {
        worker->cancel_task();
        owner_base->add_resource(ResourceType::wood, wood_paid);
        owner_base->add_resource(ResourceType::stone, stone_paid);
        return false;
    }

    return true;
}

bool Game::advance_worker_task(int worker_id, int work_amount)
{
    std::shared_ptr<Worker> worker =
        std::dynamic_pointer_cast<Worker>(find_unit(worker_id));

    if (worker == nullptr ||
        !worker->is_alive() ||
        !worker->is_busy() ||
        work_amount <= 0)
    {
        return false;
    }

    const WorkerTaskType task = worker->get_current_task();

    if (is_gathering_task(task))
    {
        const ResourceType resource = task == WorkerTaskType::gathering_wood
            ? ResourceType::wood : ResourceType::stone;
        const COORD target = worker->get_task_target();
        const bool is_player = worker->is_player_unit();

        const auto finish_gathering = [this, &worker, worker_id]()
        {
            const int wood_before =
                worker->get_storage().get_amount(ResourceType::wood);
            const int stone_before =
                worker->get_storage().get_amount(ResourceType::stone);
            const bool finished = worker->finish_task();
            if (finished)
            {
                log_transferred_resources(log_mediator, worker_id,
                    wood_before, stone_before, worker->get_storage());
            }
            return finished;
        };

        const int available_side_capacity =
            get_available_storage_capacity(is_player);
        if (available_side_capacity <= 0 || !worker->has_free_capacity())
        {
            if (!finish_gathering())
            {
                return false;
            }
            if (worker->is_alive() && worker->has_free_capacity() &&
                get_available_storage_capacity(is_player) > 0)
            {
                worker->start_gathering(resource, target);
            }
            return true;
        }

        const int amount = (std::min)(
            resource_gathering_config::amount_per_tick,
            (std::min)(worker->get_free_carry_capacity(),
                available_side_capacity));
        if (amount <= 0 || collect_resource(worker_id, resource, amount) <= 0)
        {
            if (!finish_gathering())
            {
                return false;
            }
            return true;
        }

        if (!worker->has_free_capacity() ||
            get_available_storage_capacity(is_player) <= 0)
        {
            if (!finish_gathering())
            {
                return false;
            }
            if (worker->is_alive() && worker->has_free_capacity() &&
                get_available_storage_capacity(is_player) > 0)
            {
                worker->start_gathering(resource, target);
            }
        }
        return true;
    }

    if (task != WorkerTaskType::building &&
        task != WorkerTaskType::upgrading)
    {
        return false;
    }

    FieldCell* cell = field.get_cell(worker->get_task_target());

    if (cell == nullptr || cell->get_building() == nullptr)
    {
        worker->cancel_task();
        return false;
    }

    std::shared_ptr<Building> building = cell->get_building();

    if (!building->is_alive() ||
        !same_side(
            building->is_player_building(),
            worker->is_player_unit()
        ))
    {
        worker->cancel_task();
        return false;
    }

    if (task == WorkerTaskType::building)
    {
        if (building->get_state() != BuildingState::under_construction ||
            building->get_construction_required() <= 0)
        {
            worker->cancel_task();
            return false;
        }

        building->advance_construction(work_amount);
        if (building->get_construction_progress() <
            building->get_construction_required())
        {
            return true;
        }

        if (!building->complete_construction())
        {
            return false;
        }

        log_mediator.notify(LogEvent(LogLevel::info, LogSource::building,
            "Building completed #" + std::to_string(building->get_object_id())));
        return worker->finish_task();
    }

    int building_progress = 0;
    int building_required = 0;

    if (task == WorkerTaskType::upgrading &&
        building->get_state() == BuildingState::upgrading)
    {
        building_progress = building->upgrade_progress;
        building_required = building->upgrade_required;
    }
    else
    {
        worker->cancel_task();
        return false;
    }

    if (building_progress != worker->get_task_progress() ||
        building_required != worker->get_required_progress())
    {
        return false;
    }

    building->advance_upgrade(work_amount);

    const bool completed = worker->advance_task_progress(work_amount);

    if (!completed)
    {
        return true;
    }

    const bool building_completed = building->complete_upgrade();

    if (!building_completed)
    {
        return false;
    }

    log_mediator.notify(LogEvent(LogLevel::info, LogSource::building,
        "Building upgraded #" + std::to_string(building->get_object_id())));

    return worker->finish_task();
}

bool Game::start_gathering(
    int worker_id,
    ResourceType resource,
    COORD target
)
{
    std::shared_ptr<Worker> worker =
        std::dynamic_pointer_cast<Worker>(find_unit(worker_id));

    if (worker == nullptr ||
        !worker->is_alive() ||
        worker->is_busy() ||
        !worker->has_free_capacity() ||
        get_available_storage_capacity(worker->is_player_unit()) <= 0 ||
        !field.is_valid_position(target))
    {
        return false;
    }

    return worker->start_gathering(resource, target);
}

int Game::collect_resource(
    int worker_id,
    ResourceType resource,
    int amount
)
{
    std::shared_ptr<Worker> worker =
        std::dynamic_pointer_cast<Worker>(find_unit(worker_id));

    if (worker == nullptr || !worker->is_alive())
    {
        return 0;
    }

    const int collected = worker->collect_resource(resource, amount);
    if (collected > 0)
    {
        log_mediator.notify(LogEvent(LogLevel::info, LogSource::unit,
            "Worker #" + std::to_string(worker_id) + " collected " + std::to_string(collected) +
            (resource == ResourceType::wood ? " wood" : " stone")));
    }
    return collected;
}

bool Game::cancel_worker_task(int worker_id)
{
    std::shared_ptr<Worker> worker =
        std::dynamic_pointer_cast<Worker>(find_unit(worker_id));

    if (worker == nullptr ||
        !worker->is_alive() ||
        (!is_gathering_task(worker->get_current_task()) &&
            worker->get_current_task() != WorkerTaskType::building))
    {
        return false;
    }

    const bool gathering = is_gathering_task(worker->get_current_task());
    const int wood_before = worker->get_storage().get_amount(ResourceType::wood);
    const int stone_before = worker->get_storage().get_amount(ResourceType::stone);
    const bool cancelled = worker->cancel_task();
    if (cancelled && gathering) log_transferred_resources(log_mediator, worker_id,
        wood_before, stone_before, worker->get_storage());
    return cancelled;
}

int Game::distribute_resources(int worker_id)
{
    std::shared_ptr<Worker> worker =
        std::dynamic_pointer_cast<Worker>(find_unit(worker_id));

    if (worker == nullptr || !worker->is_alive())
    {
        return 0;
    }

    std::shared_ptr<Base> owner_base = find_base(worker->is_player_unit());
    if (owner_base == nullptr)
    {
        return 0;
    }

    const int wood_before = worker->get_storage().get_amount(ResourceType::wood);
    const int stone_before = worker->get_storage().get_amount(ResourceType::stone);
    const int transferred = owner_base->distribute_resources(worker->get_storage());
    const int wood_sent = wood_before - worker->get_storage().get_amount(ResourceType::wood);
    const int stone_sent = stone_before - worker->get_storage().get_amount(ResourceType::stone);
    if (wood_sent > 0) log_mediator.notify(LogEvent(LogLevel::info, LogSource::building,
        "Worker #" + std::to_string(worker_id) + " transferred " + std::to_string(wood_sent) + " wood"));
    if (stone_sent > 0) log_mediator.notify(LogEvent(LogLevel::info, LogSource::building,
        "Worker #" + std::to_string(worker_id) + " transferred " + std::to_string(stone_sent) + " stone"));
    return transferred;
}

bool Game::start_research(
    int laboratory_id,
    ResearchType type,
    int required_work
)
{
    std::shared_ptr<Laboratory> laboratory =
        std::dynamic_pointer_cast<Laboratory>(find_building(laboratory_id));

    if (laboratory == nullptr ||
        !laboratory->is_alive() ||
        find_base_for_building(*laboratory) == nullptr)
    {
        return false;
    }

    const bool started = laboratory->start_research(type, required_work);
    if (started) log_mediator.notify(LogEvent(LogLevel::info, LogSource::building,
        "Laboratory #" + std::to_string(laboratory_id) + " started research"));
    return started;
}

bool Game::advance_research(int laboratory_id, int work_amount)
{
    std::shared_ptr<Laboratory> laboratory =
        std::dynamic_pointer_cast<Laboratory>(find_building(laboratory_id));

    if (laboratory == nullptr ||
        !laboratory->is_alive() ||
        !laboratory->is_researching() ||
        work_amount <= 0)
    {
        return false;
    }

    laboratory->advance_research(work_amount);

    if (laboratory->get_research_progress() >=
        laboratory->get_research_required())
    {
        const bool completed = laboratory->complete_research();
        if (completed) log_mediator.notify(LogEvent(LogLevel::info, LogSource::building,
            "Laboratory #" + std::to_string(laboratory_id) + " completed research"));
        return completed;
    }

    return true;
}

bool Game::heal(int hospital_id)
{
    std::shared_ptr<Hospital> hospital =
        std::dynamic_pointer_cast<Hospital>(find_building(hospital_id));

    if (hospital == nullptr ||
        !hospital->is_alive() ||
        hospital->get_state() != BuildingState::active)
    {
        return false;
    }

    int healer_count = 0;
    int total_healer_attack = 0;

    for (const auto& entry : units)
    {
        std::shared_ptr<Unit> unit = entry.second.lock();
        if (unit != nullptr &&
            unit->is_alive() &&
            unit->get_type() == UnitType::healer &&
            same_side(
                unit->is_player_unit(),
                hospital->is_player_building()
            ))
        {
            ++healer_count;
            total_healer_attack += unit->get_attack_value();
        }
    }

    if (healer_count == 0)
    {
        return false;
    }

    const int healing = hospital->calculate_healing_from_total_attack(
        total_healer_attack
    );

    if (healing <= 0)
    {
        return false;
    }

    std::shared_ptr<Unit> target;

    for (const auto& entry : units)
    {
        std::shared_ptr<Unit> unit = entry.second.lock();
        if (unit == nullptr ||
            !unit->is_alive() ||
            !same_side(
                unit->is_player_unit(),
                hospital->is_player_building()
            ) ||
            unit->get_health_value() >= unit->get_max_health_value())
        {
            continue;
        }

        if (target == nullptr ||
            static_cast<long long>(unit->get_health_value()) *
                target->get_max_health_value() <
            static_cast<long long>(target->get_health_value()) *
                unit->get_max_health_value())
        {
            target = unit;
        }
    }

    if (target == nullptr)
    {
        return false;
    }

    const int health_before = target->get_health_value();
    target->take_healing(healing);
        log_mediator.notify(LogEvent(LogLevel::info, LogSource::unit,
            "Unit #" + std::to_string(target->get_object_id()) + " healed by " + std::to_string(target->get_health_value() - health_before) + " at hospital #" + std::to_string(hospital_id)));
    return true;
}

bool Game::interact_with_neutral_object(int unit_id)
{
    std::shared_ptr<Unit> unit = find_unit(unit_id);

    if (unit == nullptr || !unit->is_alive())
    {
        return false;
    }

    std::shared_ptr<Base> owner_base = find_base(unit->is_player_unit());
    FieldCell* cell = field.get_cell(unit->get_position());

    if (owner_base == nullptr ||
        cell == nullptr ||
        cell->get_neutral_object() == nullptr ||
        !cell->get_neutral_object()->is_active())
    {
        return false;
    }

    NeutralObject* object = cell->get_neutral_object().get();
    const char symbol = object->get_symbol();
    const InteractionContext context{ *unit, *owner_base };

    if (!object->interact(context))
    {
        return false;
    }

    cell->remove_neutral_object();
    log_mediator.notify(LogEvent(LogLevel::info, LogSource::environment,
        "Unit #" + std::to_string(unit_id) + " successfully interacted with neutral object '" + symbol + "'"));

    GameEvent event(
        EventType::neutral_object_interacted,
        unit->is_player_unit(),
        unit->get_position(),
        unit->get_object_id(),
        symbol
    );
    mediator.notify(event);

    return true;
}

bool Game::place_neutral_object(
    COORD position,
    std::unique_ptr<NeutralObject> object
)
{
    return field.place_neutral_object(position, std::move(object));
}

LogMediator& Game::get_log_mediator()
{
    return log_mediator;
}

bool Game::subscribe_observer(const std::shared_ptr<Observer>& observer)
{
    return mediator.subscribe(observer);
}

void Game::unsubscribe_observer(const Observer* observer)
{
    mediator.unsubscribe(observer);
}

const Field& Game::get_field() const
{
    return field;
}

std::shared_ptr<Base> Game::get_base(bool is_player) const
{
    return find_base(is_player);
}

std::shared_ptr<Unit> Game::get_unit(int unit_id) const
{
    return find_unit(unit_id);
}

std::shared_ptr<Building> Game::get_building(int building_id) const
{
    return find_building(building_id);
}

std::vector<int> Game::get_unit_ids() const
{
    std::vector<int> ids;
    ids.reserve(units.size());

    for (const auto& entry : units)
    {
        if (!entry.second.expired())
        {
            ids.push_back(entry.first);
        }
    }

    std::sort(ids.begin(), ids.end());
    return ids;
}

std::vector<int> Game::get_building_ids() const
{
    std::vector<int> ids;
    ids.reserve(buildings.size());

    for (const auto& entry : buildings)
    {
        if (!entry.second.expired())
        {
            ids.push_back(entry.first);
        }
    }

    std::sort(ids.begin(), ids.end());
    return ids;
}
