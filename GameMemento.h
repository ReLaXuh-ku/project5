#pragma once

#include <cstdint>
#include <vector>

#include "BuildingState.h"
#include "BuildingType.h"
#include "ResearchType.h"
#include "ResourceType.h"
#include "UnitType.h"
#include "WorkerTaskType.h"

struct PositionData { std::int16_t x = 0; std::int16_t y = 0; };

struct ResourceStorageData
{
    std::int32_t capacity = 0;
    std::int32_t wood_amount = 0;
    std::int32_t stone_amount = 0;
};

struct WorkerData
{
    ResourceStorageData carried_resources;
    WorkerTaskType current_task = WorkerTaskType::none;
    PositionData task_target;
    std::int32_t task_progress = 0;
    std::int32_t required_progress = 0;
    std::uint64_t task_generation = 0;
};

struct SpyData
{
    ResourceStorageData stolen_resources;
};

struct UnitData
{
    std::int32_t object_id = 0;
    UnitType type = UnitType::worker;
    bool is_player = false;
    PositionData position;
    std::int32_t health = 0;
    std::int32_t maximum_health = 0;
    std::int32_t armor = 0;
    std::int32_t attack = 0;
    std::int32_t range = 0;
    std::int32_t speed = 0;
    bool death_logged = false;
    bool death_notified = false;
    WorkerData worker;
    SpyData spy;
};

struct BarracksData
{
    std::int32_t health_upgrade_bonus = 0;
    std::int32_t armor_upgrade_bonus = 0;
};

struct WarehouseData
{
    ResourceStorageData storage;
    std::int32_t capacity_per_level = 0;
    std::int32_t health_upgrade_bonus = 0;
    std::int32_t armor_upgrade_bonus = 0;
};

struct HospitalData
{
    std::int32_t hospital_power = 0;
    std::int32_t hospital_power_upgrade_bonus = 0;
    std::int32_t health_upgrade_bonus = 0;
    std::int32_t armor_upgrade_bonus = 0;
};

struct LaboratoryData
{
    std::int32_t health_upgrade_bonus = 0;
    std::int32_t armor_upgrade_bonus = 0;
    bool health_upgrade_researched = false;
    bool cannoneer_researched = false;
    bool samurai_researched = false;
    ResearchType current_research = ResearchType::unit_health_upgrade;
    bool research_in_progress = false;
    std::int32_t research_progress = 0;
    std::int32_t research_required = 0;
    std::uint64_t research_generation = 0;
};

struct BaseData
{
    ResourceStorageData storage;
    std::int32_t capacity_per_level = 0;
    std::int32_t health_upgrade_bonus = 0;
    std::int32_t armor_upgrade_bonus = 0;
    std::int32_t max_buildings = 0;
    std::int32_t max_units = 0;
    std::int32_t buildings_per_level = 0;
    std::int32_t units_per_level = 0;
    std::int32_t current_buildings = 0;
    std::int32_t current_units = 0;
    std::vector<std::int32_t> warehouse_ids;
    std::vector<std::int32_t> registered_unit_ids;
    std::vector<std::int32_t> registered_building_ids;
};

struct BuildingData
{
    std::int32_t object_id = 0;
    BuildingType type = BuildingType::base;
    bool is_player = false;
    PositionData position;
    std::int32_t health = 0;
    std::int32_t maximum_health = 0;
    std::int32_t armor = 0;
    BuildingState state = BuildingState::under_construction;
    std::int32_t level = 0;
    std::int32_t construction_progress = 0;
    std::int32_t construction_required = 0;
    std::int32_t upgrade_progress = 0;
    std::int32_t upgrade_required = 0;
    BarracksData barracks;
    WarehouseData warehouse;
    HospitalData hospital;
    LaboratoryData laboratory;
    BaseData base;
};

enum class TerrainTypeData { none, forest, rock, swamp };
struct TerrainData { TerrainTypeData type = TerrainTypeData::none; PositionData position; };

enum class NeutralObjectTypeData { training_camp, trap, treasure_chest, power_fountain };
struct NeutralObjectData
{
    NeutralObjectTypeData type = NeutralObjectTypeData::training_camp;
    PositionData position;
    bool active = false;
};

struct CellData
{
    PositionData position;
    TerrainData terrain;
    std::int32_t unit_id = 0;
    std::int32_t building_id = 0;
    bool has_neutral_object = false;
    NeutralObjectData neutral_object;
};

struct MapData
{
    std::int32_t width = 0;
    std::int32_t height = 0;
    std::vector<CellData> cells;
};

struct MovementTaskData
{
    std::int32_t unit_id = 0;
    PositionData requested_target;
    PositionData reachable_target;
    std::vector<PositionData> route;
    std::uint64_t next_step = 0;
    std::uint64_t generation = 0;
};

struct MovementGenerationData
{
    std::int32_t unit_id = 0;
    std::uint64_t generation = 0;
};

struct GameProgressData
{
    std::int32_t next_object_id = 1;
    std::int32_t player_base_id = 0;
    std::int32_t enemy_base_id = 0;
    std::vector<MovementTaskData> movement_tasks;
    std::vector<MovementGenerationData> movement_generations;
};

struct GameMemento
{
    static constexpr std::uint32_t current_schema_version = 1;
    std::uint32_t schema_version = current_schema_version;
    MapData map;
    std::vector<UnitData> units;
    std::vector<BuildingData> buildings;
    std::vector<NeutralObjectData> neutral_objects;
    GameProgressData progress;
};
