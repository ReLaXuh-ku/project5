#include "GameMementoCodec.h"
#include "FileValidator.h"

#include <limits>
#include <stdexcept>
#include <string>
#include <algorithm>
#include <cstdlib>
#include <unordered_map>
#include <unordered_set>

namespace
{
    constexpr std::uint32_t max_objects = 100000;
    constexpr std::uint32_t max_cells = 1000000;
    constexpr std::uint32_t max_route = 1000000;

    void require_limit(std::size_t count, std::uint32_t maximum, const char* label)
    {
        if (count > maximum)
            throw std::length_error(std::string("Collection limit exceeded: ") + label);
    }

    bool inside(const PositionData& p, std::int32_t width, std::int32_t height)
    {
        return p.x >= 0 && p.y >= 0 && p.x < width && p.y < height;
    }

    void validate_storage(const ResourceStorageData& storage, const char* label)
    {
        const std::int64_t amount = static_cast<std::int64_t>(storage.wood_amount) + storage.stone_amount;
        if (storage.capacity < 0 || storage.wood_amount < 0 || storage.stone_amount < 0 || amount > storage.capacity)
            throw std::runtime_error(std::string("Invalid resource storage: ") + label);
    }

    void validate_memento(const GameMemento& m)
    {
        if (m.map.width <= 0 || m.map.height <= 0 || m.map.width > 32768 || m.map.height > 32768)
            throw std::runtime_error("Invalid map dimensions");
        const std::uint64_t cell_total = static_cast<std::uint64_t>(m.map.width) * static_cast<std::uint64_t>(m.map.height);
        if (cell_total > max_cells || cell_total != m.map.cells.size())
            throw std::runtime_error("Map cell count does not match map dimensions");

        require_limit(m.map.cells.size(), max_cells, "map cells");
        require_limit(m.units.size(), max_objects, "units");
        require_limit(m.buildings.size(), max_objects, "buildings");
        require_limit(m.progress.movement_tasks.size(), max_objects, "movement tasks");
        require_limit(m.progress.movement_generations.size(), max_objects, "movement generations");

        std::unordered_map<std::int32_t, const UnitData*> units;
        std::unordered_map<std::int32_t, const BuildingData*> buildings;
        std::unordered_set<std::int32_t> object_ids;
        std::int32_t maximum_id = 0;
        std::unordered_set<std::uint64_t> worker_process_targets;
        for (const UnitData& unit : m.units)
        {
            if (static_cast<int>(unit.type) < 0 || static_cast<int>(unit.type) > static_cast<int>(UnitType::spy) ||
                static_cast<int>(unit.worker.current_task) < 0 || static_cast<int>(unit.worker.current_task) > static_cast<int>(WorkerTaskType::upgrading))
                throw std::runtime_error("Invalid unit or worker task type");
            if (unit.object_id <= 0 || !object_ids.insert(unit.object_id).second)
                throw std::runtime_error("Unit IDs must be positive and unique");
            maximum_id = (std::max)(maximum_id, unit.object_id);
            if (!inside(unit.position, m.map.width, m.map.height)) throw std::runtime_error("Unit coordinate is outside the map");
            if (unit.health <= 0 || unit.maximum_health < unit.health || unit.armor < 0 || unit.attack < 0 || unit.range <= 0 || unit.speed <= 0)
                throw std::runtime_error("Invalid unit characteristics");
            validate_storage(unit.worker.carried_resources, "worker inventory");
            validate_storage(unit.spy.stolen_resources, "spy inventory");
            if (unit.type == UnitType::worker)
            {
                if (unit.worker.carried_resources.capacity != 100 || unit.worker.task_progress < 0 || unit.worker.required_progress < 0)
                    throw std::runtime_error("Invalid worker state");
                if (unit.worker.current_task != WorkerTaskType::none && !inside(unit.worker.task_target, m.map.width, m.map.height))
                    throw std::runtime_error("Worker task coordinate is outside the map");
                if (unit.worker.current_task == WorkerTaskType::upgrading && unit.worker.required_progress <= 0)
                    throw std::runtime_error("Invalid worker upgrade progress");
                if ((unit.worker.current_task == WorkerTaskType::building ||
                    unit.worker.current_task == WorkerTaskType::gathering_wood ||
                    unit.worker.current_task == WorkerTaskType::gathering_stone) &&
                    (unit.worker.task_progress != 0 || unit.worker.required_progress != 0))
                    throw std::runtime_error("Worker task contains progress not used by that task type");
                if (unit.worker.current_task == WorkerTaskType::none &&
                    (unit.worker.task_progress != 0 || unit.worker.required_progress != 0))
                    throw std::runtime_error("Idle worker has task progress");
            }
            else if (unit.worker.current_task != WorkerTaskType::none || unit.worker.task_progress != 0 || unit.worker.required_progress != 0 ||
                unit.worker.task_generation != 0 || unit.worker.carried_resources.capacity != 0 ||
                unit.worker.carried_resources.wood_amount != 0 || unit.worker.carried_resources.stone_amount != 0 ||
                unit.worker.task_target.x != 0 || unit.worker.task_target.y != 0)
                throw std::runtime_error("Non-worker contains worker task state");
            if (unit.type == UnitType::spy && unit.spy.stolen_resources.capacity != 100)
                throw std::runtime_error("Invalid spy resource capacity");
            if (unit.type != UnitType::spy && (unit.spy.stolen_resources.capacity != 0 ||
                unit.spy.stolen_resources.wood_amount != 0 || unit.spy.stolen_resources.stone_amount != 0))
                throw std::runtime_error("Non-spy contains stolen resources");
            units.emplace(unit.object_id, &unit);
        }

        for (const BuildingData& building : m.buildings)
        {
            if (static_cast<int>(building.type) < 0 || static_cast<int>(building.type) > static_cast<int>(BuildingType::hospital) ||
                static_cast<int>(building.state) < 0 || static_cast<int>(building.state) > static_cast<int>(BuildingState::destroyed) ||
                static_cast<int>(building.laboratory.current_research) < 0 ||
                static_cast<int>(building.laboratory.current_research) > static_cast<int>(ResearchType::unlock_samurai))
                throw std::runtime_error("Invalid building, state, or research type");
            if (building.object_id <= 0 || !object_ids.insert(building.object_id).second)
                throw std::runtime_error("Building IDs must be positive and unique");
            maximum_id = (std::max)(maximum_id, building.object_id);
            if (!inside(building.position, m.map.width, m.map.height)) throw std::runtime_error("Building coordinate is outside the map");
            if (building.health <= 0 || building.maximum_health < building.health || building.armor < 0 || building.level < 0 || building.level > 3 || building.state == BuildingState::destroyed)
                throw std::runtime_error("Invalid building characteristics");
            if (building.construction_progress < 0 || building.construction_required < 0 || building.upgrade_progress < 0 || building.upgrade_required < 0)
                throw std::runtime_error("Negative building process progress");
            if (building.state == BuildingState::under_construction)
            {
                if (building.level != 0 || building.construction_required <= 0 || building.construction_progress > building.construction_required)
                    throw std::runtime_error("Invalid construction state");
            }
            else if (building.construction_progress != 0 || building.construction_required != 0)
                throw std::runtime_error("Completed building contains construction progress");
            if (building.state == BuildingState::upgrading)
            {
                if (building.level <= 0 || building.level >= 3 || building.upgrade_required <= 0 || building.upgrade_progress > building.upgrade_required)
                    throw std::runtime_error("Invalid upgrade state");
            }
            else if (building.upgrade_progress != 0 || building.upgrade_required != 0)
                throw std::runtime_error("Non-upgrading building contains upgrade progress");
            validate_storage(building.base.storage, "base storage");
            validate_storage(building.warehouse.storage, "warehouse storage");
            if (building.type == BuildingType::base)
            {
                const BaseData& base = building.base;
                require_limit(base.warehouse_ids.size(), max_objects, "base warehouses");
                require_limit(base.registered_unit_ids.size(), max_objects, "base units");
                require_limit(base.registered_building_ids.size(), max_objects, "base buildings");
                if (base.capacity_per_level < 0 || base.health_upgrade_bonus < 0 || base.armor_upgrade_bonus < 0 ||
                    base.max_buildings < 0 || base.max_units < 0 || base.current_buildings < 0 || base.current_units < 0 ||
                    base.current_buildings > base.max_buildings || base.current_units > base.max_units ||
                    base.current_buildings != static_cast<std::int32_t>(base.registered_building_ids.size()) ||
                    base.current_units != static_cast<std::int32_t>(base.registered_unit_ids.size()))
                    throw std::runtime_error("Invalid base limits");
                require_limit(base.warehouse_ids.size(), max_objects, "base warehouses");
                require_limit(base.registered_unit_ids.size(), max_objects, "base units");
                require_limit(base.registered_building_ids.size(), max_objects, "base buildings");
                auto unique_positive = [](const std::vector<std::int32_t>& ids, const char* label)
                {
                    std::unordered_set<std::int32_t> seen;
                    for (const auto id : ids) if (id <= 0 || !seen.insert(id).second)
                        throw std::runtime_error(std::string("Invalid or repeated ID in ") + label);
                };
                unique_positive(base.warehouse_ids, "base warehouse list");
                unique_positive(base.registered_unit_ids, "base unit list");
                unique_positive(base.registered_building_ids, "base building list");
            }
            if (building.type == BuildingType::laboratory)
            {
                const auto& lab = building.laboratory;
                if (lab.research_progress < 0 || lab.research_required < 0 ||
                    (lab.research_in_progress && (lab.research_required <= 0 || lab.research_progress > lab.research_required)) ||
                    (!lab.research_in_progress && (lab.research_progress != 0 || lab.research_required != 0)))
                    throw std::runtime_error("Invalid laboratory research state");
            }
            buildings.emplace(building.object_id, &building);
        }

        std::unordered_set<std::uint64_t> seen_cells;
        std::unordered_set<std::int32_t> placed_units;
        std::unordered_set<std::int32_t> placed_buildings;
        for (const CellData& cell : m.map.cells)
        {
            if (static_cast<int>(cell.terrain.type) < 0 || static_cast<int>(cell.terrain.type) > static_cast<int>(TerrainTypeData::swamp) ||
                static_cast<int>(cell.neutral_object.type) < 0 || static_cast<int>(cell.neutral_object.type) > static_cast<int>(NeutralObjectTypeData::power_fountain))
                throw std::runtime_error("Invalid terrain or neutral object type");
            if (!inside(cell.position, m.map.width, m.map.height)) throw std::runtime_error("Cell coordinate is outside the map");
            const std::uint64_t key = static_cast<std::uint64_t>(cell.position.y) * m.map.width + cell.position.x;
            if (!seen_cells.insert(key).second) throw std::runtime_error("Duplicate map cell coordinate");
            if (cell.unit_id != 0 && cell.building_id != 0) throw std::runtime_error("Cell contains both a unit and a building");
            if (cell.unit_id != 0)
            {
                const auto it = units.find(cell.unit_id);
                if (it == units.end() || it->second->position.x != cell.position.x || it->second->position.y != cell.position.y || !placed_units.insert(cell.unit_id).second)
                    throw std::runtime_error("Invalid or duplicate unit placement in map");
            }
            if (cell.building_id != 0)
            {
                const auto it = buildings.find(cell.building_id);
                if (it == buildings.end() || it->second->position.x != cell.position.x || it->second->position.y != cell.position.y || !placed_buildings.insert(cell.building_id).second)
                    throw std::runtime_error("Invalid or duplicate building placement in map");
            }
            if (cell.terrain.type != TerrainTypeData::none &&
                (cell.terrain.position.x != cell.position.x || cell.terrain.position.y != cell.position.y))
                throw std::runtime_error("Terrain coordinate does not match its cell");
            if (cell.has_neutral_object && (!cell.neutral_object.active ||
                cell.neutral_object.position.x != cell.position.x || cell.neutral_object.position.y != cell.position.y))
                throw std::runtime_error("Invalid neutral object placement");
        }
        if (placed_units.size() != units.size() || placed_buildings.size() != buildings.size())
            throw std::runtime_error("An entity is missing from map placement data");
        if (m.progress.next_object_id < 0 || (m.progress.next_object_id > 0 && m.progress.next_object_id <= maximum_id))
            throw std::runtime_error("Invalid next object ID");

        std::unordered_set<std::int32_t> movement_ids;
        for (const auto& task : m.progress.movement_tasks)
        {
            const auto unit = units.find(task.unit_id);
            if (unit == units.end() || !movement_ids.insert(task.unit_id).second || task.generation == 0 ||
                task.next_step > task.route.size() || task.route.empty() || !inside(task.reachable_target, m.map.width, m.map.height))
                throw std::runtime_error("Invalid movement task");
            require_limit(task.route.size(), max_route, "movement route");
            if (task.route.back().x != task.reachable_target.x || task.route.back().y != task.reachable_target.y)
                throw std::runtime_error("Movement route does not end at reachable target");
            if (task.next_step > 0 && (unit->second->position.x != task.route[task.next_step - 1].x || unit->second->position.y != task.route[task.next_step - 1].y))
                throw std::runtime_error("Movement progress does not match unit position");
            if (task.next_step == 0 && (task.route.front().x == unit->second->position.x && task.route.front().y == unit->second->position.y))
                throw std::runtime_error("Movement route does not advance from unit position");
            std::unordered_set<std::uint64_t> route_cells;
            for (std::size_t i = 0; i < task.route.size(); ++i)
            {
                const PositionData current = task.route[i];
                if (!inside(current, m.map.width, m.map.height)) throw std::runtime_error("Movement route coordinate is outside the map");
                const std::uint64_t key = static_cast<std::uint64_t>(current.y) * m.map.width + current.x;
                if (!route_cells.insert(key).second) throw std::runtime_error("Movement route revisits a cell");
                if (i > 0)
                {
                    const int dx = static_cast<int>(current.x) - task.route[i - 1].x;
                    const int dy = static_cast<int>(current.y) - task.route[i - 1].y;
                    if (std::abs(dx) + std::abs(dy) != 1) throw std::runtime_error("Movement route contains non-adjacent cells");
                }
            }
            if (task.next_step == 0 && route_cells.count(static_cast<std::uint64_t>(unit->second->position.y) * m.map.width + unit->second->position.x) != 0)
                throw std::runtime_error("Movement route does not advance from unit position");
        }
        std::unordered_set<std::int32_t> generation_ids;
        for (const auto& generation : m.progress.movement_generations)
            if (generation.unit_id <= 0 || generation.generation == 0 || !generation_ids.insert(generation.unit_id).second)
                throw std::runtime_error("Invalid or duplicate movement generation ID");
        for (const auto& task : m.progress.movement_tasks)
        {
            const auto it = std::find_if(m.progress.movement_generations.begin(), m.progress.movement_generations.end(),
                [&](const MovementGenerationData& g) { return g.unit_id == task.unit_id; });
            if (it == m.progress.movement_generations.end() || it->generation != task.generation)
                throw std::runtime_error("Movement generation does not match active task");
        }
        if (m.progress.player_base_id != 0)
        {
            const auto it = buildings.find(m.progress.player_base_id);
            if (it == buildings.end() || it->second->type != BuildingType::base || !it->second->is_player)
                throw std::runtime_error("Player base ID does not refer to the player base");
        }
        if (m.progress.enemy_base_id != 0)
        {
            const auto it = buildings.find(m.progress.enemy_base_id);
            if (it == buildings.end() || it->second->type != BuildingType::base || it->second->is_player)
                throw std::runtime_error("Enemy base ID does not refer to the enemy base");
        }
        if (m.progress.player_base_id != 0 && m.progress.player_base_id == m.progress.enemy_base_id)
            throw std::runtime_error("Player and enemy base IDs must differ");

        for (const BuildingData& base_building : m.buildings)
        {
            if (base_building.type != BuildingType::base) continue;
            const BaseData& base = base_building.base;
            for (const auto id : base.registered_unit_ids)
            {
                const auto it = units.find(id);
                if (it == units.end() || it->second->is_player != base_building.is_player)
                    throw std::runtime_error("Base registration references an invalid unit");
            }
            for (const auto id : base.registered_building_ids)
            {
                const auto it = buildings.find(id);
                if (it == buildings.end() || it->second->type == BuildingType::base || it->second->is_player != base_building.is_player)
                    throw std::runtime_error("Base registration references an invalid building");
            }
            for (const auto id : base.warehouse_ids)
            {
                const auto it = buildings.find(id);
                if (it == buildings.end() || it->second->type != BuildingType::warehouse || it->second->is_player != base_building.is_player)
                    throw std::runtime_error("Base warehouse list references an invalid warehouse");
            }
        }

        for (const UnitData& unit : m.units)
        {
            if (unit.type != UnitType::worker || unit.worker.current_task == WorkerTaskType::none) continue;
            if (unit.worker.current_task == WorkerTaskType::building || unit.worker.current_task == WorkerTaskType::upgrading)
            {
                const auto target = std::find_if(m.buildings.begin(), m.buildings.end(), [&](const BuildingData& b)
                { return b.position.x == unit.worker.task_target.x && b.position.y == unit.worker.task_target.y; });
                if (target == m.buildings.end() || target->is_player != unit.is_player ||
                    (unit.worker.current_task == WorkerTaskType::building && target->state != BuildingState::under_construction) ||
                    (unit.worker.current_task == WorkerTaskType::upgrading &&
                        (target->state != BuildingState::upgrading || target->upgrade_progress != unit.worker.task_progress || target->upgrade_required != unit.worker.required_progress)))
                    throw std::runtime_error("Worker task does not match its target building");
                const std::uint64_t target_key =
                    static_cast<std::uint64_t>(target->position.y) * static_cast<std::uint64_t>(m.map.width) +
                    static_cast<std::uint64_t>(target->position.x);
                if (!worker_process_targets.insert(target_key).second)
                    throw std::runtime_error("Multiple workers reference the same active building process");
            }
        }
    }

    class Writer
    {
    public:
        std::vector<std::uint8_t> bytes;
        void u8(std::uint8_t value)
        {
            if (bytes.size() >= GameMementoCodec::maximum_file_size)
                throw std::length_error("Encoded data exceeds 64 MiB limit");
            bytes.push_back(value);
        }
        void u16(std::uint16_t value) { u8(value & 0xff); u8((value >> 8) & 0xff); }
        void u32(std::uint32_t value) { for (int i = 0; i < 4; ++i) u8((value >> (i * 8)) & 0xff); }
        void u64(std::uint64_t value) { for (int i = 0; i < 8; ++i) u8(static_cast<std::uint8_t>(value >> (i * 8))); }
        void i32(std::int32_t value) { u32(static_cast<std::uint32_t>(value)); }
        void boolean(bool value) { u8(value ? 1 : 0); }
        template<class E> void enumeration(E value) { u8(static_cast<std::uint8_t>(value)); }
        void position(const PositionData& p) { u16(static_cast<std::uint16_t>(p.x)); u16(static_cast<std::uint16_t>(p.y)); }
        template<class V, class F> void vector(const V& values, F write_item)
        {
            if (values.size() > (std::numeric_limits<std::uint32_t>::max)())
                throw std::length_error("DTO collection exceeds uint32 count");
            u32(static_cast<std::uint32_t>(values.size()));
            for (const auto& value : values) write_item(value);
        }
    };

    class Reader
    {
        const std::uint8_t* data;
        std::size_t size;
        std::size_t offset = 0;
    public:
        Reader(const std::uint8_t* data, std::size_t size) : data(data), size(size)
        {
            if (size != 0 && data == nullptr) throw std::invalid_argument("Null payload buffer");
        }
        std::uint8_t u8()
        {
            if (offset >= size) throw std::runtime_error("Truncated payload");
            return data[offset++];
        }
        std::uint16_t u16() { const auto a = u8(); const auto b = u8(); return static_cast<std::uint16_t>(a | (b << 8)); }
        std::uint32_t u32() { std::uint32_t v = 0; for (int i = 0; i < 4; ++i) v |= static_cast<std::uint32_t>(u8()) << (i * 8); return v; }
        std::uint64_t u64() { std::uint64_t v = 0; for (int i = 0; i < 8; ++i) v |= static_cast<std::uint64_t>(u8()) << (i * 8); return v; }
        std::int32_t i32()
        {
            const std::uint32_t value = u32();
            if (value <= static_cast<std::uint32_t>((std::numeric_limits<std::int32_t>::max)()))
                return static_cast<std::int32_t>(value);
            return -1 - static_cast<std::int32_t>(~value);
        }
        bool boolean() { const auto v = u8(); if (v > 1) throw std::runtime_error("Invalid bool value"); return v != 0; }
        template<class E> E enumeration(std::uint8_t maximum, const char* name)
        {
            const auto v = u8();
            if (v > maximum) throw std::runtime_error(std::string("Invalid enum: ") + name);
            return static_cast<E>(v);
        }
        PositionData position()
        {
            const auto signed_coordinate = [](std::uint16_t value)
            {
                if (value <= static_cast<std::uint16_t>((std::numeric_limits<std::int16_t>::max)()))
                    return static_cast<std::int16_t>(value);
                return static_cast<std::int16_t>(-1 - static_cast<std::int32_t>(static_cast<std::uint16_t>(~value)));
            };
            return { signed_coordinate(u16()), signed_coordinate(u16()) };
        }
        std::uint32_t count(std::uint32_t maximum, const char* name)
        {
            const auto n = u32();
            if (n > maximum) throw std::length_error(std::string("Collection limit exceeded: ") + name);
            return n;
        }
        bool done() const { return offset == size; }
    };

    void write_storage(Writer& w, const ResourceStorageData& d) { w.i32(d.capacity); w.i32(d.wood_amount); w.i32(d.stone_amount); }
    ResourceStorageData read_storage(Reader& r) { return { r.i32(), r.i32(), r.i32() }; }
    void write_base(Writer& w, const BaseData& d)
    {
        write_storage(w, d.storage); w.i32(d.capacity_per_level); w.i32(d.health_upgrade_bonus); w.i32(d.armor_upgrade_bonus);
        w.i32(d.max_buildings); w.i32(d.max_units); w.i32(d.buildings_per_level); w.i32(d.units_per_level);
        w.i32(d.current_buildings); w.i32(d.current_units);
        w.vector(d.warehouse_ids, [&](auto v) { w.i32(v); });
        w.vector(d.registered_unit_ids, [&](auto v) { w.i32(v); });
        w.vector(d.registered_building_ids, [&](auto v) { w.i32(v); });
    }
    BaseData read_base(Reader& r)
    {
        BaseData d; d.storage = read_storage(r); d.capacity_per_level = r.i32(); d.health_upgrade_bonus = r.i32(); d.armor_upgrade_bonus = r.i32();
        d.max_buildings = r.i32(); d.max_units = r.i32(); d.buildings_per_level = r.i32(); d.units_per_level = r.i32();
        d.current_buildings = r.i32(); d.current_units = r.i32();
        auto read_ids = [&](std::vector<std::int32_t>& ids, const char* label) { const auto n = r.count(max_objects, label); ids.reserve(n); for (std::uint32_t i = 0; i < n; ++i) ids.push_back(r.i32()); };
        read_ids(d.warehouse_ids, "base warehouses"); read_ids(d.registered_unit_ids, "base units"); read_ids(d.registered_building_ids, "base buildings"); return d;
    }
    void write_unit(Writer& w, const UnitData& d)
    {
        w.i32(d.object_id); w.enumeration(d.type); w.boolean(d.is_player); w.position(d.position); w.i32(d.health); w.i32(d.maximum_health); w.i32(d.armor); w.i32(d.attack); w.i32(d.range); w.i32(d.speed); w.boolean(d.death_logged); w.boolean(d.death_notified);
        write_storage(w, d.worker.carried_resources); w.enumeration(d.worker.current_task); w.position(d.worker.task_target); w.i32(d.worker.task_progress); w.i32(d.worker.required_progress); w.u64(d.worker.task_generation);
        write_storage(w, d.spy.stolen_resources);
    }
    UnitData read_unit(Reader& r)
    {
        UnitData d; d.object_id = r.i32(); d.type = r.enumeration<UnitType>(6, "UnitType"); d.is_player = r.boolean(); d.position = r.position(); d.health = r.i32(); d.maximum_health = r.i32(); d.armor = r.i32(); d.attack = r.i32(); d.range = r.i32(); d.speed = r.i32(); d.death_logged = r.boolean(); d.death_notified = r.boolean();
        d.worker.carried_resources = read_storage(r); d.worker.current_task = r.enumeration<WorkerTaskType>(4, "WorkerTaskType"); d.worker.task_target = r.position(); d.worker.task_progress = r.i32(); d.worker.required_progress = r.i32(); d.worker.task_generation = r.u64(); d.spy.stolen_resources = read_storage(r); return d;
    }
    void write_building(Writer& w, const BuildingData& d)
    {
        w.i32(d.object_id); w.enumeration(d.type); w.boolean(d.is_player); w.position(d.position); w.i32(d.health); w.i32(d.maximum_health); w.i32(d.armor); w.enumeration(d.state); w.i32(d.level); w.i32(d.construction_progress); w.i32(d.construction_required); w.i32(d.upgrade_progress); w.i32(d.upgrade_required);
        w.i32(d.barracks.health_upgrade_bonus); w.i32(d.barracks.armor_upgrade_bonus);
        write_storage(w, d.warehouse.storage); w.i32(d.warehouse.capacity_per_level); w.i32(d.warehouse.health_upgrade_bonus); w.i32(d.warehouse.armor_upgrade_bonus);
        w.i32(d.hospital.hospital_power); w.i32(d.hospital.hospital_power_upgrade_bonus); w.i32(d.hospital.health_upgrade_bonus); w.i32(d.hospital.armor_upgrade_bonus);
        w.i32(d.laboratory.health_upgrade_bonus); w.i32(d.laboratory.armor_upgrade_bonus); w.boolean(d.laboratory.health_upgrade_researched); w.boolean(d.laboratory.cannoneer_researched); w.boolean(d.laboratory.samurai_researched); w.enumeration(d.laboratory.current_research); w.boolean(d.laboratory.research_in_progress); w.i32(d.laboratory.research_progress); w.i32(d.laboratory.research_required); w.u64(d.laboratory.research_generation);
        write_base(w, d.base);
    }
    BuildingData read_building(Reader& r)
    {
        BuildingData d; d.object_id = r.i32(); d.type = r.enumeration<BuildingType>(4, "BuildingType"); d.is_player = r.boolean(); d.position = r.position(); d.health = r.i32(); d.maximum_health = r.i32(); d.armor = r.i32(); d.state = r.enumeration<BuildingState>(3, "BuildingState"); d.level = r.i32(); d.construction_progress = r.i32(); d.construction_required = r.i32(); d.upgrade_progress = r.i32(); d.upgrade_required = r.i32();
        d.barracks = { r.i32(), r.i32() }; d.warehouse.storage = read_storage(r); d.warehouse.capacity_per_level = r.i32(); d.warehouse.health_upgrade_bonus = r.i32(); d.warehouse.armor_upgrade_bonus = r.i32();
        d.hospital = { r.i32(), r.i32(), r.i32(), r.i32() };
        d.laboratory.health_upgrade_bonus = r.i32(); d.laboratory.armor_upgrade_bonus = r.i32(); d.laboratory.health_upgrade_researched = r.boolean(); d.laboratory.cannoneer_researched = r.boolean(); d.laboratory.samurai_researched = r.boolean(); d.laboratory.current_research = r.enumeration<ResearchType>(2, "ResearchType"); d.laboratory.research_in_progress = r.boolean(); d.laboratory.research_progress = r.i32(); d.laboratory.research_required = r.i32(); d.laboratory.research_generation = r.u64(); d.base = read_base(r); return d;
    }
    void write_neutral(Writer& w, const NeutralObjectData& d) { w.enumeration(d.type); w.position(d.position); w.boolean(d.active); }
    NeutralObjectData read_neutral(Reader& r) { NeutralObjectData d; d.type = r.enumeration<NeutralObjectTypeData>(3, "NeutralObjectType"); d.position = r.position(); d.active = r.boolean(); return d; }
    void write_cell(Writer& w, const CellData& d)
    {
        w.position(d.position); w.enumeration(d.terrain.type); w.position(d.terrain.position); w.i32(d.unit_id); w.i32(d.building_id); w.boolean(d.has_neutral_object); write_neutral(w, d.neutral_object);
    }
    CellData read_cell(Reader& r)
    {
        CellData d; d.position = r.position(); d.terrain.type = r.enumeration<TerrainTypeData>(3, "TerrainType"); d.terrain.position = r.position(); d.unit_id = r.i32(); d.building_id = r.i32(); d.has_neutral_object = r.boolean(); d.neutral_object = read_neutral(r); return d;
    }
    void write_movement(Writer& w, const MovementTaskData& d)
    {
        w.i32(d.unit_id); w.position(d.requested_target); w.position(d.reachable_target); w.vector(d.route, [&](const PositionData& p) { w.position(p); }); w.u64(d.next_step); w.u64(d.generation);
    }
    MovementTaskData read_movement(Reader& r)
    {
        MovementTaskData d; d.unit_id = r.i32(); d.requested_target = r.position(); d.reachable_target = r.position(); const auto n = r.count(max_route, "movement route"); d.route.reserve(n); for (std::uint32_t i = 0; i < n; ++i) d.route.push_back(r.position()); d.next_step = r.u64(); d.generation = r.u64(); return d;
    }
}

std::uint32_t GameMementoCodec::crc32(const std::uint8_t* data, std::size_t size)
{
    if (size != 0 && data == nullptr) throw std::invalid_argument("Null CRC32 buffer");
    std::uint32_t crc = 0xffffffffu;
    for (std::size_t i = 0; i < size; ++i)
    {
        crc ^= data[i];
        for (int bit = 0; bit < 8; ++bit) crc = (crc >> 1) ^ ((crc & 1) ? 0xedb88320u : 0u);
    }
    return crc ^ 0xffffffffu;
}

std::vector<std::uint8_t> GameMementoCodec::encode_payload(const GameMemento& m)
{
    if (m.schema_version != GameMemento::current_schema_version) throw std::runtime_error("Unsupported GameMemento schema version");
    validate_memento(m);
    Writer w; w.u32(m.schema_version); w.i32(m.map.width); w.i32(m.map.height);
    w.vector(m.map.cells, [&](const CellData& c) { write_cell(w, c); });
    w.vector(m.units, [&](const UnitData& u) { write_unit(w, u); });
    w.vector(m.buildings, [&](const BuildingData& b) { write_building(w, b); });
    w.i32(m.progress.next_object_id); w.i32(m.progress.player_base_id); w.i32(m.progress.enemy_base_id);
    w.vector(m.progress.movement_tasks, [&](const MovementTaskData& t) { write_movement(w, t); });
    w.vector(m.progress.movement_generations, [&](const MovementGenerationData& g) { w.i32(g.unit_id); w.u64(g.generation); });
    if (w.bytes.size() > maximum_file_size - header_size) throw std::length_error("Payload exceeds maximum save file size");
    return std::move(w.bytes);
}

void GameMementoCodec::validate_structure(const GameMemento& memento)
{
    if (memento.schema_version != GameMemento::current_schema_version)
        throw std::runtime_error("Unsupported GameMemento schema version");
    validate_memento(memento);
}

GameMemento GameMementoCodec::decode_payload(const std::uint8_t* data, std::size_t size)
{
    if (size > maximum_file_size - header_size) throw std::length_error("Payload exceeds maximum save file size");
    Reader r(data, size); GameMemento m; m.schema_version = r.u32();
    if (m.schema_version != GameMemento::current_schema_version) throw std::runtime_error("Unsupported GameMemento schema version");
    m.map.width = r.i32(); m.map.height = r.i32();
    auto n = r.count(max_cells, "map cells"); m.map.cells.reserve(n); for (std::uint32_t i = 0; i < n; ++i) m.map.cells.push_back(read_cell(r));
    n = r.count(max_objects, "units"); m.units.reserve(n); for (std::uint32_t i = 0; i < n; ++i) m.units.push_back(read_unit(r));
    n = r.count(max_objects, "buildings"); m.buildings.reserve(n); for (std::uint32_t i = 0; i < n; ++i) m.buildings.push_back(read_building(r));
    m.progress.next_object_id = r.i32(); m.progress.player_base_id = r.i32(); m.progress.enemy_base_id = r.i32();
    n = r.count(max_objects, "movement tasks"); m.progress.movement_tasks.reserve(n); for (std::uint32_t i = 0; i < n; ++i) m.progress.movement_tasks.push_back(read_movement(r));
    n = r.count(max_objects, "movement generations"); m.progress.movement_generations.reserve(n); for (std::uint32_t i = 0; i < n; ++i) m.progress.movement_generations.push_back({ r.i32(), r.u64() });
    if (!r.done()) throw std::runtime_error("Trailing bytes in payload");
    validate_memento(m);
    return m;
}

std::vector<std::uint8_t> GameMementoCodec::encode_file(const GameMemento& m)
{
    const auto payload = encode_payload(m);
    Writer w;
    constexpr char signature[] = "GAME_SAVE_V1";
    for (int i = 0; i < 12; ++i) w.u8(static_cast<std::uint8_t>(signature[i]));
    w.u16(FileValidator::current_format_version); w.u64(payload.size()); w.u32(crc32(payload.data(), payload.size()));
    w.bytes.insert(w.bytes.end(), payload.begin(), payload.end());
    return std::move(w.bytes);
}

GameMemento GameMementoCodec::decode_file(const std::uint8_t* data, std::size_t size)
{
    const ValidatedPayloadView payload = FileValidator::validate_container(data, size);
    return decode_payload(payload.data, payload.size);
}
