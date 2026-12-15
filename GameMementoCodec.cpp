#include "GameMementoCodec.h"

#include <limits>
#include <stdexcept>
#include <string>

namespace
{
    constexpr char signature[] = "GAME_SAVE_V1";
    constexpr std::uint16_t format_version = 1;
    constexpr std::uint32_t max_objects = 100000;
    constexpr std::uint32_t max_cells = 1000000;
    constexpr std::uint32_t max_route = 1000000;

    void require_limit(std::size_t count, std::uint32_t maximum, const char* label)
    {
        if (count > maximum)
            throw std::length_error(std::string("Collection limit exceeded: ") + label);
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
    require_limit(m.map.cells.size(), max_cells, "map cells");
    require_limit(m.units.size(), max_objects, "units");
    require_limit(m.buildings.size(), max_objects, "buildings");
    require_limit(m.progress.movement_tasks.size(), max_objects, "movement tasks");
    require_limit(m.progress.movement_generations.size(), max_objects, "movement generations");
    for (const auto& building : m.buildings)
    {
        require_limit(building.base.warehouse_ids.size(), max_objects, "base warehouses");
        require_limit(building.base.registered_unit_ids.size(), max_objects, "base units");
        require_limit(building.base.registered_building_ids.size(), max_objects, "base buildings");
    }
    for (const auto& movement : m.progress.movement_tasks)
        require_limit(movement.route.size(), max_route, "movement route");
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
    return m;
}

std::vector<std::uint8_t> GameMementoCodec::encode_file(const GameMemento& m)
{
    const auto payload = encode_payload(m);
    Writer w;
    for (int i = 0; i < 12; ++i) w.u8(static_cast<std::uint8_t>(signature[i]));
    w.u16(format_version); w.u64(payload.size()); w.u32(crc32(payload.data(), payload.size()));
    w.bytes.insert(w.bytes.end(), payload.begin(), payload.end());
    return std::move(w.bytes);
}

GameMemento GameMementoCodec::decode_file(const std::uint8_t* data, std::size_t size)
{
    if (size > maximum_file_size) throw std::length_error("Save file exceeds 64 MiB limit");
    if (size < header_size) throw std::runtime_error("Truncated save header");
    if (data == nullptr) throw std::invalid_argument("Null save file buffer");
    for (int i = 0; i < 12; ++i) if (data[i] != static_cast<std::uint8_t>(signature[i])) throw std::runtime_error("Invalid save signature");
    Reader header(data + 12, 14);
    if (header.u16() != format_version) throw std::runtime_error("Unsupported file format version");
    const auto payload_size = header.u64(); const auto expected_crc = header.u32();
    if (payload_size > maximum_file_size - header_size) throw std::length_error("Payload exceeds maximum save file size");
    if (payload_size != size - header_size) throw std::runtime_error("Payload size does not match file length");
    const auto actual_crc = crc32(data + header_size, static_cast<std::size_t>(payload_size));
    if (actual_crc != expected_crc) throw std::runtime_error("Payload CRC32 mismatch");
    return decode_payload(data + header_size, static_cast<std::size_t>(payload_size));
}
