#include "GameMementoTests.h"

#include "GameMementoCodec.h"
#include "GameLoader.h"
#include "GameSaver.h"
#include "Game.h"
#include "CommandThread.h"
#include "GameThread.h"
#include "GameFacade.h"
#include "ThreadSafeQueue.h"
#include "GameEventLog.h"
#include "Worker.h"
#include "Bruiser.h"
#include "Samurai.h"
#include "Soldier.h"
#include "Healer.h"
#include "Cannoneer.h"
#include "Spy.h"
#include "Laboratory.h"
#include "Barracks.h"
#include "Warehouse.h"
#include "Hospital.h"

#include <Windows.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <condition_variable>
#include <mutex>
#include <streambuf>
#include <sstream>
#include <thread>
#include <stdexcept>
#include <string>

namespace
{
    GameMemento make_fixture()
    {
        GameMemento m;
        m.map.width = 4; m.map.height = 4;
        CellData c; c.position = { 0, 0 }; c.terrain = { TerrainTypeData::forest, { 0, 0 } }; c.unit_id = 17;
        c.has_neutral_object = true; c.neutral_object = { NeutralObjectTypeData::trap, { 0, 0 }, true };
        for (std::int16_t y = 0; y < 4; ++y)
            for (std::int16_t x = 0; x < 4; ++x)
            {
                CellData cell; cell.position = { x, y }; cell.terrain.position = cell.position;
                if (x == 0 && y == 0) cell = c;
                m.map.cells.push_back(cell);
            }
        UnitData u; u.object_id = 17; u.type = UnitType::worker; u.is_player = true; u.position = { 0, 0 }; u.health = 81; u.maximum_health = 100; u.armor = 4; u.attack = 6; u.range = 1; u.speed = 2; u.death_logged = true;
        u.worker.carried_resources = { 100, 25, 3 }; u.worker.current_task = WorkerTaskType::gathering_wood; u.worker.task_target = { 1, 0 }; u.worker.task_generation = 8;
        m.units.push_back(u);
        BuildingData b; b.object_id = 18; b.type = BuildingType::laboratory; b.is_player = true; b.position = { 1, 0 }; b.health = 900; b.maximum_health = 1000; b.armor = 9; b.state = BuildingState::active; b.level = 2;
        m.map.cells[1].building_id = 18;
        b.laboratory = { 20, 5, true, true, false, ResearchType::unlock_samurai, true, 12, 30, 7 };
        m.buildings.push_back(b);
        BuildingData base; base.object_id = 1; base.type = BuildingType::base; base.is_player = true; base.position = { 0, 1 }; base.health = 1000; base.maximum_health = 1000; base.armor = 5; base.state = BuildingState::active; base.level = 1; base.base.storage = { 2000, 100, 200 }; base.base.max_units = 10; base.base.max_buildings = 10; base.base.registered_unit_ids = { 17 }; base.base.registered_building_ids = { 18 }; base.base.current_units = 1; base.base.current_buildings = 1;
        m.map.cells[4].building_id = 1;
        m.buildings.push_back(base);
        m.progress = { 20, 1, 0, {}, { { 17, 9 }, { 24, 4 } } };
        MovementTaskData task; task.unit_id = 17; task.requested_target = { 3, 0 }; task.reachable_target = { 3, 0 }; task.route = { { 1, 0 }, { 2, 0 }, { 3, 0 } }; task.generation = 9;
        m.progress.movement_tasks.push_back(task);
        return m;
    }

    GameMemento make_empty_world()
    {
        GameMemento m;
        m.map.width = 1; m.map.height = 1;
        CellData cell; cell.position = { 0, 0 }; cell.terrain.position = cell.position;
        m.map.cells.push_back(cell);
        return m;
    }

    GameMemento make_restore_fixture()
    {
        GameMemento m;
        m.map.width = 5; m.map.height = 5;
        for (std::int16_t y = 0; y < 5; ++y)
            for (std::int16_t x = 0; x < 5; ++x)
            {
                CellData cell; cell.position = { x, y }; cell.terrain.position = cell.position;
                if (x == 0 && y == 4) cell.terrain.type = TerrainTypeData::forest;
                if (x == 1 && y == 4) cell.terrain.type = TerrainTypeData::rock;
                if (x == 2 && y == 4) cell.terrain.type = TerrainTypeData::swamp;
                if (x == 1 && y == 0) { cell.has_neutral_object = true; cell.neutral_object = { NeutralObjectTypeData::training_camp, cell.position, true }; }
                if (x == 1 && y == 1) { cell.has_neutral_object = true; cell.neutral_object = { NeutralObjectTypeData::trap, cell.position, true }; }
                if (x == 1 && y == 3) { cell.has_neutral_object = true; cell.neutral_object = { NeutralObjectTypeData::treasure_chest, cell.position, true }; }
                if (x == 2 && y == 3) { cell.has_neutral_object = true; cell.neutral_object = { NeutralObjectTypeData::power_fountain, cell.position, true }; }
                m.map.cells.push_back(cell);
            }
        const auto place_unit = [&](std::int32_t id, UnitType type, PositionData p)
        {
            UnitData u; u.object_id = id; u.type = type; u.is_player = true; u.position = p;
            u.health = 90; u.maximum_health = 120; u.armor = 7; u.attack = 21; u.range = 2; u.speed = 2;
            if (type == UnitType::worker) u.worker.carried_resources = { 100, 25, 3 };
            if (type == UnitType::spy) u.spy.stolen_resources = { 100, 12, 4 };
            const std::size_t index = static_cast<std::size_t>(p.y) * 5 + p.x;
            m.map.cells[index].unit_id = id;
            m.units.push_back(u);
        };
        place_unit(100, UnitType::worker, { 0, 0 });
        place_unit(101, UnitType::bruiser, { 0, 2 });
        place_unit(102, UnitType::samurai, { 1, 2 });
        place_unit(103, UnitType::soldier, { 2, 2 });
        place_unit(104, UnitType::healer, { 3, 2 });
        place_unit(105, UnitType::cannoneer, { 4, 2 });
        place_unit(106, UnitType::spy, { 0, 3 });
        place_unit(107, UnitType::worker, { 3, 3 });
        m.units.front().worker.current_task = WorkerTaskType::gathering_wood;
        m.units.front().worker.task_target = { 4, 3 };
        m.units.front().worker.task_generation = 8;
        m.units.back().worker.current_task = WorkerTaskType::building;
        m.units.back().worker.task_target = { 2, 1 };
        m.units.back().worker.task_generation = 5;

        const auto place_building = [&](BuildingData b)
        {
            m.map.cells[static_cast<std::size_t>(b.position.y) * 5 + b.position.x].building_id = b.object_id;
            m.buildings.push_back(std::move(b));
        };
        BuildingData player; player.object_id = 1; player.type = BuildingType::base; player.is_player = true;
        player.position = { 0, 1 }; player.health = 1800; player.maximum_health = 2000; player.armor = 15;
        player.state = BuildingState::active; player.level = 1;
        player.base.storage = { 2000, 300, 150 }; player.base.capacity_per_level = 300;
        player.base.health_upgrade_bonus = 200; player.base.armor_upgrade_bonus = 5;
        player.base.max_buildings = 10; player.base.max_units = 10; player.base.buildings_per_level = 2; player.base.units_per_level = 3;
        player.base.current_units = 8; player.base.current_buildings = 4;
        player.base.registered_unit_ids = { 100, 101, 102, 103, 104, 105, 106, 107 };
        player.base.registered_building_ids = { 3, 4, 5, 6 }; player.base.warehouse_ids = { 5 };
        place_building(player);

        BuildingData enemy = player; enemy.object_id = 2; enemy.is_player = false; enemy.position = { 4, 4 };
        enemy.base.current_units = 0; enemy.base.current_buildings = 0;
        enemy.base.registered_unit_ids.clear(); enemy.base.registered_building_ids.clear(); enemy.base.warehouse_ids.clear();
        place_building(enemy);

        BuildingData lab; lab.object_id = 3; lab.type = BuildingType::laboratory; lab.is_player = true;
        lab.position = { 4, 0 }; lab.health = 950; lab.maximum_health = 1000; lab.armor = 9;
        lab.state = BuildingState::active; lab.level = 3;
        lab.laboratory = { 20, 5, true, true, true, ResearchType::unlock_samurai, true, 12, 30, 7 };
        place_building(lab);
        BuildingData barracks; barracks.object_id = 4; barracks.type = BuildingType::barracks; barracks.is_player = true;
        barracks.position = { 2, 1 }; barracks.health = 600; barracks.maximum_health = 1300; barracks.armor = 10;
        barracks.state = BuildingState::under_construction; barracks.construction_progress = 3; barracks.construction_required = 10;
        barracks.barracks = { 200, 5 }; place_building(barracks);
        BuildingData warehouse; warehouse.object_id = 5; warehouse.type = BuildingType::warehouse; warehouse.is_player = true;
        warehouse.position = { 3, 1 }; warehouse.health = 1000; warehouse.maximum_health = 1000; warehouse.armor = 5;
        warehouse.state = BuildingState::active; warehouse.level = 1; warehouse.warehouse = { { 1200, 100, 200 }, 300, 200, 5 };
        place_building(warehouse);
        BuildingData hospital; hospital.object_id = 6; hospital.type = BuildingType::hospital; hospital.is_player = true;
        hospital.position = { 4, 1 }; hospital.health = 1200; hospital.maximum_health = 1200; hospital.armor = 5;
        hospital.state = BuildingState::active; hospital.level = 1; hospital.hospital = { 30, 30, 200, 5 };
        place_building(hospital);

        MovementTaskData movement; movement.unit_id = 100; movement.requested_target = { 3, 0 };
        movement.reachable_target = { 3, 0 }; movement.route = { { 1, 0 }, { 2, 0 }, { 3, 0 } }; movement.generation = 9;
        m.progress = { 200, 1, 2, { movement }, { { 100, 9 }, { 106, 4 } } };
        return m;
    }

    GameMemento make_idle_restore_fixture()
    {
        GameMemento m = make_restore_fixture();
        for (UnitData& unit : m.units)
        {
            if (unit.type == UnitType::worker)
            {
                unit.worker.current_task = WorkerTaskType::none;
                unit.worker.task_target = {};
                unit.worker.task_progress = 0;
                unit.worker.required_progress = 0;
            }
        }
        for (BuildingData& building : m.buildings)
        {
            if (building.type == BuildingType::laboratory)
            {
                building.laboratory.research_in_progress = false;
                building.laboratory.research_progress = 0;
                building.laboratory.research_required = 0;
            }
        }
        m.progress.movement_tasks.clear();
        return m;
    }

    void require(bool condition, const char* message)
    {
        if (!condition) throw std::runtime_error(message);
    }

    void expect_throw(const std::function<void()>& action, const char* message)
    {
        try { action(); } catch (...) { return; }
        throw std::runtime_error(message);
    }

    void put_u32(std::vector<std::uint8_t>& data, std::size_t offset, std::uint32_t value)
    {
        for (int i = 0; i < 4; ++i) data.at(offset + i) = static_cast<std::uint8_t>(value >> (i * 8));
    }

    void update_crc(std::vector<std::uint8_t>& file)
    {
        put_u32(file, 22, GameMementoCodec::crc32(file.data() + GameMementoCodec::header_size,
            file.size() - GameMementoCodec::header_size));
    }

    void write_bytes(const std::filesystem::path& path, const std::vector<std::uint8_t>& bytes)
    {
        std::ofstream output(path, std::ios::binary | std::ios::trunc);
        if (!output) throw std::runtime_error("Could not create diagnostic save file");
        for (const auto byte : bytes) output.put(static_cast<char>(byte));
        output.close();
        if (output.fail()) throw std::runtime_error("Could not write diagnostic save file");
    }

    void expect_loader_throw(const std::filesystem::path& path, const char* message)
    {
        expect_throw([&] { (void)GameLoader{}.load(path.string()); }, message);
    }

    void run_case(const char* name, const std::function<void()>& test)
    {
        test();
        std::cout << "[PASS] " << name << '\n';
    }

    class SignalBuffer : public std::streambuf
    {
    private:
        mutable std::mutex mutex;
        std::condition_variable changed;
        std::string contents;

        void append(const char* text, std::size_t size)
        {
            {
                std::lock_guard<std::mutex> lock(mutex);
                contents.append(text, size);
            }
            changed.notify_all();
        }

    protected:
        std::streamsize xsputn(const char* text, std::streamsize size) override
        {
            if (size > 0) append(text, static_cast<std::size_t>(size));
            return size;
        }

        int_type overflow(int_type character) override
        {
            if (traits_type::eq_int_type(character, traits_type::eof()))
                return traits_type::not_eof(character);
            const char value = traits_type::to_char_type(character);
            append(&value, 1);
            return character;
        }

    public:
        bool wait_for_occurrences(const std::string& value, std::size_t count,
            std::chrono::milliseconds timeout)
        {
            std::unique_lock<std::mutex> lock(mutex);
            return changed.wait_for(lock, timeout, [&]
            {
                std::size_t found = 0;
                std::size_t offset = 0;
                while ((offset = contents.find(value, offset)) != std::string::npos)
                {
                    ++found;
                    offset += value.size();
                }
                return found >= count;
            });
        }

        std::string snapshot() const
        {
            std::lock_guard<std::mutex> lock(mutex);
            return contents;
        }

        std::size_t occurrences(const std::string& value) const
        {
            const std::string copy = snapshot();
            std::size_t count = 0;
            std::size_t offset = 0;
            while ((offset = copy.find(value, offset)) != std::string::npos)
            {
                ++count;
                offset += value.size();
            }
            return count;
        }
    };

    class StreamRedirect
    {
    private:
        std::ostream& output;
        std::streambuf* previous;

    public:
        StreamRedirect(std::ostream& output, std::streambuf* replacement)
            : output(output), previous(output.rdbuf(replacement))
        {
        }

        ~StreamRedirect() { output.rdbuf(previous); }
    };
}

int run_game_memento_tests()
{
    try
    {
        run_case("CRC-32/ISO-HDLC known vector", [] {
            constexpr std::array<std::uint8_t, 9> text = { '1','2','3','4','5','6','7','8','9' };
            require(GameMementoCodec::crc32(text.data(), text.size()) == 0xcbf43926u, "CRC known vector mismatch");
        });
        run_case("DTO payload round-trip and deterministic encoding", [] {
            const auto payload = GameMementoCodec::encode_payload(make_fixture());
            const auto decoded = GameMementoCodec::decode_payload(payload.data(), payload.size());
            require(GameMementoCodec::encode_payload(decoded) == payload, "Payload round-trip mismatch");
            require(GameMementoCodec::encode_file(decoded) == GameMementoCodec::encode_file(make_fixture()), "File serialization is nondeterministic");
        });
        run_case("empty DTO collections", [] {
            GameMemento empty = make_empty_world();
            const auto bytes = GameMementoCodec::encode_file(empty);
            const auto decoded = GameMementoCodec::decode_file(bytes.data(), bytes.size());
            require(decoded.map.cells.size() == 1 && decoded.units.empty() && decoded.buildings.empty(), "Empty entity collections changed");
        });
        run_case("invalid enum and bool", [] {
            auto payload = GameMementoCodec::encode_payload(make_fixture());
            payload[408] = 0xff;
            expect_throw([&] { (void)GameMementoCodec::decode_payload(payload.data(), payload.size()); }, "Invalid enum accepted");
            payload = GameMementoCodec::encode_payload(make_fixture()); payload[409] = 2;
            expect_throw([&] { (void)GameMementoCodec::decode_payload(payload.data(), payload.size()); }, "Invalid bool accepted");
        });
        run_case("invalid DTO coordinates and routes", [] {
            GameMemento invalid = make_fixture();
            invalid.map.cells.front().position.x = 4;
            expect_throw([&] { (void)GameMementoCodec::encode_payload(invalid); }, "Out-of-map cell accepted");
            invalid = make_fixture();
            invalid.progress.movement_tasks.front().route[1] = { 1, 1 };
            expect_throw([&] { (void)GameMementoCodec::encode_payload(invalid); }, "Non-adjacent route accepted");
        });
        run_case("truncated file and collection limit", [] {
            auto bytes = GameMementoCodec::encode_file(make_fixture()); bytes.pop_back();
            expect_throw([&] { (void)GameMementoCodec::decode_file(bytes.data(), bytes.size()); }, "Truncated file accepted");
            GameMemento valid_empty = make_empty_world();
            auto payload = GameMementoCodec::encode_payload(valid_empty); put_u32(payload, 12, 1000001);
            expect_throw([&] { (void)GameMementoCodec::decode_payload(payload.data(), payload.size()); }, "Oversized collection accepted");
            auto oversized = valid_empty;
            oversized.map.cells.resize(1000001);
            expect_throw([&] { (void)GameMementoCodec::encode_payload(oversized); }, "Encoder accepted oversized collection");
        });
        run_case("GameLoader reads a previously saved file", [] {
            const auto path = std::filesystem::temp_directory_path() / (L"project5_loader_test_" + std::to_wstring(GetCurrentProcessId()) + L".gsv");
            struct Cleanup { std::filesystem::path path; ~Cleanup() { std::error_code e; std::filesystem::remove(path, e); } } cleanup{ path };
            const GameMemento source = make_fixture();
            GameSaver{}.save(path, source);
            const GameMemento loaded = GameLoader{}.load(path.string());
            require(GameMementoCodec::encode_payload(loaded) == GameMementoCodec::encode_payload(source), "Loaded DTO differs from saved DTO");
            std::size_t neutral_count = 0;
            for (const auto& cell : loaded.map.cells) neutral_count += cell.has_neutral_object ? 1U : 0U;
            require(neutral_count == 1, "Neutral object was duplicated or lost");
        });
        run_case("GameLoader rejects empty and truncated files", [] {
            const auto path = std::filesystem::temp_directory_path() / (L"project5_loader_bad_" + std::to_wstring(GetCurrentProcessId()) + L".gsv");
            struct Cleanup { std::filesystem::path path; ~Cleanup() { std::error_code e; std::filesystem::remove(path, e); } } cleanup{ path };
            write_bytes(path, {}); expect_loader_throw(path, "Empty file accepted");
            write_bytes(path, std::vector<std::uint8_t>(10)); expect_loader_throw(path, "Truncated header accepted");
            auto bytes = GameMementoCodec::encode_file(make_fixture()); bytes.resize(20);
            write_bytes(path, bytes); expect_loader_throw(path, "Truncated header body accepted");
            bytes = GameMementoCodec::encode_file(make_fixture()); bytes.pop_back();
            write_bytes(path, bytes); expect_loader_throw(path, "Truncated payload accepted");
            {
                std::ofstream oversized(path, std::ios::binary | std::ios::trunc);
                oversized.seekp(static_cast<std::streamoff>(GameMementoCodec::maximum_file_size));
                oversized.put('x');
            }
            expect_loader_throw(path, "Oversized on-disk file accepted");
        });
        run_case("GameLoader rejects header and length corruption", [] {
            const auto path = std::filesystem::temp_directory_path() / (L"project5_loader_header_" + std::to_wstring(GetCurrentProcessId()) + L".gsv");
            struct Cleanup { std::filesystem::path path; ~Cleanup() { std::error_code e; std::filesystem::remove(path, e); } } cleanup{ path };
            auto bytes = GameMementoCodec::encode_file(make_fixture()); bytes[0] = 0;
            write_bytes(path, bytes); expect_loader_throw(path, "Missing signature accepted");
            bytes = GameMementoCodec::encode_file(make_fixture()); bytes[12] = 99;
            write_bytes(path, bytes); expect_loader_throw(path, "Unknown format version accepted");
            bytes = GameMementoCodec::encode_file(make_fixture()); bytes.push_back(0);
            write_bytes(path, bytes); expect_loader_throw(path, "Trailing bytes accepted");
            bytes = GameMementoCodec::encode_file(make_fixture()); put_u32(bytes, 14, 0);
            write_bytes(path, bytes); expect_loader_throw(path, "Incorrect payload size accepted");
            bytes = GameMementoCodec::encode_file(make_fixture()); bytes.back() ^= 1;
            write_bytes(path, bytes); expect_loader_throw(path, "Corrupted CRC accepted");
        });
        run_case("GameLoader rejects invalid DTO fields without partial result", [] {
            const auto path = std::filesystem::temp_directory_path() / (L"project5_loader_dto_" + std::to_wstring(GetCurrentProcessId()) + L".gsv");
            struct Cleanup { std::filesystem::path path; ~Cleanup() { std::error_code e; std::filesystem::remove(path, e); } } cleanup{ path };
            auto bytes = GameMementoCodec::encode_file(make_fixture());
            bytes[26 + 408] = 0xff; update_crc(bytes); write_bytes(path, bytes);
            expect_loader_throw(path, "Invalid enum accepted by loader");
            bytes = GameMementoCodec::encode_file(make_fixture()); bytes[26 + 409] = 2; update_crc(bytes); write_bytes(path, bytes);
            expect_loader_throw(path, "Invalid bool accepted by loader");
            bytes = GameMementoCodec::encode_file(make_fixture()); put_u32(bytes, 26 + 16 + 9, 999); update_crc(bytes); write_bytes(path, bytes);
            expect_loader_throw(path, "Invalid cell reference accepted");

            GameMemento result; result.map.width = -17;
            try { result = GameLoader{}.load(path.string()); }
            catch (const std::exception&) {}
            require(result.map.width == -17, "Failed load modified the caller's prior DTO");
        });
        run_case("file size limit and CRC rejection", [] {
            const std::uint8_t byte = 0;
            expect_throw([&] { (void)GameMementoCodec::decode_file(&byte, static_cast<std::size_t>(GameMementoCodec::maximum_file_size + 1)); }, "Oversized file accepted");
            auto bytes = GameMementoCodec::encode_file(make_fixture()); bytes.back() ^= 1;
            expect_throw([&] { (void)GameMementoCodec::decode_file(bytes.data(), bytes.size()); }, "Corrupt payload accepted");
            bytes = GameMementoCodec::encode_file(make_fixture()); bytes[0] = 0;
            expect_throw([&] { (void)GameMementoCodec::decode_file(bytes.data(), bytes.size()); }, "Invalid signature accepted");
            bytes = GameMementoCodec::encode_file(make_fixture()); bytes[12] = 2;
            expect_throw([&] { (void)GameMementoCodec::decode_file(bytes.data(), bytes.size()); }, "Unknown format version accepted");
        });
        run_case("atomic GameSaver write", [] {
            const auto path = std::filesystem::temp_directory_path() / (L"project5_codec_test_" + std::to_wstring(GetCurrentProcessId()) + L".gsv");
            struct Cleanup { std::filesystem::path path; ~Cleanup() { std::error_code e; std::filesystem::remove(path, e); } } cleanup{ path };
            GameSaver{}.save(path, make_fixture());
            std::ifstream input(path, std::ios::binary);
            require(input.is_open(), "Saved file not found");
            std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(input)), {});
            input.close();
            require(GameMementoCodec::decode_file(bytes.data(), bytes.size()).units.size() == 1, "Saved file failed verification");
            GameSaver{}.save(path, make_empty_world());
            std::ifstream replaced(path, std::ios::binary);
            std::vector<std::uint8_t> replaced_bytes((std::istreambuf_iterator<char>(replaced)), {});
            replaced.close();
            require(GameMementoCodec::decode_file(replaced_bytes.data(), replaced_bytes.size()).units.empty(), "Existing file was not replaced");
            const auto stable_bytes = replaced_bytes;
            GameMemento invalid = make_fixture();
            invalid.schema_version = GameMemento::current_schema_version + 1;
            expect_throw([&] { GameSaver{}.save(path, invalid); }, "Invalid memento was written");
            std::ifstream after_failure(path, std::ios::binary);
            const std::vector<std::uint8_t> after_failure_bytes(
                (std::istreambuf_iterator<char>(after_failure)), {});
            require(after_failure_bytes == stable_bytes,
                "A failed save damaged the existing save file");
        });
        run_case("transactional restoration of empty world", [] {
            Game game(3, 3);
            const GameMemento empty = make_empty_world();
            game.restore_memento(empty);
            require(GameMementoCodec::encode_payload(game.create_memento()) ==
                GameMementoCodec::encode_payload(empty), "Empty world restoration differs from DTO");
        });
        run_case("restores dynamic types, processes, links, IDs, and round-trip state", [] {
            const GameMemento source = make_restore_fixture();
            Game first(2, 2);
            first.restore_memento(source);
            const GameMemento after_first = first.create_memento();
            require(GameMementoCodec::encode_payload(after_first) ==
                GameMementoCodec::encode_payload(source), "Restored snapshot differs from source DTO");
            require(dynamic_cast<Worker*>(first.get_unit(100).get()) != nullptr &&
                dynamic_cast<Bruiser*>(first.get_unit(101).get()) != nullptr &&
                dynamic_cast<Samurai*>(first.get_unit(102).get()) != nullptr &&
                dynamic_cast<Soldier*>(first.get_unit(103).get()) != nullptr &&
                dynamic_cast<Healer*>(first.get_unit(104).get()) != nullptr &&
                dynamic_cast<Cannoneer*>(first.get_unit(105).get()) != nullptr &&
                dynamic_cast<Spy*>(first.get_unit(106).get()) != nullptr,
                "A unit was restored with the wrong concrete type");
            require(dynamic_cast<Laboratory*>(first.get_building(3).get()) != nullptr &&
                dynamic_cast<Barracks*>(first.get_building(4).get()) != nullptr &&
                dynamic_cast<Warehouse*>(first.get_building(5).get()) != nullptr &&
                dynamic_cast<Hospital*>(first.get_building(6).get()) != nullptr,
                "A building was restored with the wrong concrete type");
            const Field& restored_field = first.get_field();
            require(restored_field.get_cell(COORD{ 0, 4 })->get_terrain().is_present() &&
                restored_field.get_cell(COORD{ 1, 4 })->get_terrain().is_present() &&
                restored_field.get_cell(COORD{ 2, 4 })->get_terrain().is_present(),
                "Terrain was not restored");

            Game second(1, 1);
            second.restore_memento(after_first);
            require(GameMementoCodec::encode_payload(second.create_memento()) ==
                GameMementoCodec::encode_payload(after_first), "Two-step world round-trip differs");
            const int new_id = second.create_unit(3, UnitType::samurai, COORD{ 1, 4 });
            require(new_id == 200 && second.get_unit(new_id) != nullptr,
                "Object ID sequence was not restored for new entities");
        });
        run_case("round-trip preserves units from both sides and distinct characteristics", [] {
            GameMemento source = make_restore_fixture();
            UnitData enemy_unit;
            enemy_unit.object_id = 108;
            enemy_unit.type = UnitType::bruiser;
            enemy_unit.is_player = false;
            enemy_unit.position = { 3, 4 };
            enemy_unit.health = 37;
            enemy_unit.maximum_health = 145;
            enemy_unit.armor = 11;
            enemy_unit.attack = 29;
            enemy_unit.range = 3;
            enemy_unit.speed = 4;
            source.units.push_back(enemy_unit);
            source.map.cells[23].unit_id = enemy_unit.object_id;
            auto enemy_base = std::find_if(source.buildings.begin(), source.buildings.end(),
                [](const BuildingData& building) { return building.object_id == 2; });
            require(enemy_base != source.buildings.end(), "Enemy base missing from fixture");
            enemy_base->base.registered_unit_ids.push_back(enemy_unit.object_id);
            enemy_base->base.current_units = 1;

            Game restored(2, 2);
            restored.restore_memento(source);
            const GameMemento actual = restored.create_memento();
            require(GameMementoCodec::encode_payload(actual) ==
                GameMementoCodec::encode_payload(source),
                "Restored both-side DTO differs from source");
            const auto found = std::find_if(actual.units.begin(), actual.units.end(),
                [](const UnitData& unit) { return unit.object_id == 108; });
            require(found != actual.units.end() && !found->is_player &&
                found->health == 37 && found->maximum_health == 145 &&
                found->armor == 11 && found->attack == 29 &&
                found->range == 3 && found->speed == 4,
                "Enemy unit identity or characteristics changed during restore");
            require(actual.progress.next_object_id > 108,
                "Next object ID is not beyond IDs restored for both sides");
        });
        run_case("failed restoration leaves the existing world unchanged", [] {
            Game game(2, 2);
            game.restore_memento(make_restore_fixture());
            const auto before = GameMementoCodec::encode_payload(game.create_memento());
            const auto verify_unchanged = [&] {
                require(GameMementoCodec::encode_payload(game.create_memento()) == before,
                    "Failed restoration modified the existing world");
            };

            GameMemento invalid = make_restore_fixture();
            invalid.units[1].object_id = invalid.units[0].object_id;
            expect_throw([&] { game.restore_memento(invalid); }, "Duplicate ID restoration succeeded"); verify_unchanged();

            invalid = make_restore_fixture();
            invalid.map.cells[1].unit_id = 101;
            expect_throw([&] { game.restore_memento(invalid); }, "Cell and unit registry mismatch was accepted"); verify_unchanged();

            invalid = make_restore_fixture();
            invalid.buildings[0].base.warehouse_ids = { 3 };
            expect_throw([&] { game.restore_memento(invalid); }, "Invalid warehouse reference was accepted"); verify_unchanged();

            invalid = make_restore_fixture();
            invalid.map.cells[0].building_id = 1;
            expect_throw([&] { game.restore_memento(invalid); }, "Conflicting cell placement was accepted"); verify_unchanged();

            invalid = make_restore_fixture();
            invalid.units[1].type = static_cast<UnitType>(99);
            expect_throw([&] { game.restore_memento(invalid); }, "Unknown dynamic unit type was accepted"); verify_unchanged();

            invalid = make_restore_fixture();
            auto& movement = invalid.progress.movement_tasks.front();
            movement.requested_target = { 3, 1 }; movement.reachable_target = { 3, 1 };
            movement.route.push_back({ 3, 1 });
            expect_throw([&] { game.restore_memento(invalid); }, "Blocked active movement was accepted"); verify_unchanged();
        });
        run_case("load command uses FIFO GameThread execution and preserves observers", [] {
            const auto path = std::filesystem::temp_directory_path() /
                (L"project5 integration save " + std::to_wstring(GetCurrentProcessId()) + L".gsv");
            struct Cleanup { std::filesystem::path path; ~Cleanup() { std::error_code e; std::filesystem::remove(path, e); } } cleanup{ path };
            const GameMemento source = make_restore_fixture();
            GameSaver{}.save(path, source);

            Game game(2, 2);
            game.restore_memento(source);
            auto event_log = std::make_shared<GameEventLog>();
            SignalBuffer output_capture;
            SignalBuffer log_capture;
            {
                StreamRedirect output_redirect(std::cout, &output_capture);
                StreamRedirect log_redirect(std::clog, &log_capture);
                ThreadSafeQueue<std::string> input_queue;
                ThreadSafeQueue<CommandRequest> command_queue;
                std::mutex output_mutex;
                GameFacade facade(game, event_log);
                GameThread game_thread(game, facade, event_log, command_queue,
                    output_mutex, std::chrono::milliseconds(500));
                CommandThread command_thread(input_queue, command_queue, facade,
                    [&game_thread] { game_thread.notify_command_arrival(); });
                game_thread.start();
                command_thread.start();
                const std::string quoted_path = "\"" + path.string() + "\"";
                require(input_queue.push("load " + quoted_path), "Could not queue first load command");
                require(input_queue.push("load " + quoted_path), "Could not queue repeated load command");
                require(input_queue.push("train 3 samurai 4 3"), "Could not queue command after load");
                const bool rendered = output_capture.wait_for_occurrences(
                    "Successful commands in history: 1", 1, std::chrono::seconds(5));
                if (!rendered)
                {
                    command_thread.stop();
                    game_thread.stop();
                    throw std::runtime_error("GameThread did not finish load command batch");
                }
                command_thread.stop();
                game_thread.stop();
            }

            require(output_capture.occurrences("Field 5x5") == 1,
                "A load command batch caused more than one display refresh");
            require(log_capture.occurrences("[load] Game state loaded") == 2,
                "Repeated loads did not produce exactly one load log each");
            const auto entries = event_log->get_entries();
            require(entries.size() == 1 && entries.front().find("created Samurai #200") != std::string::npos,
                "EventRelay or GameEventLog subscription was duplicated or lost");
            require(game.get_unit(100)->get_position().X == 0 &&
                game.get_unit(100)->get_position().Y == 0 && game.get_unit(200) != nullptr,
                "Pre-load process snapshot ran against the replaced model or FIFO command was lost");
        });
        run_case("restored processes resume on the next GameThread tick", [] {
            const auto path = std::filesystem::temp_directory_path() /
                (L"project5 process resume " + std::to_wstring(GetCurrentProcessId()) + L".gsv");
            struct Cleanup { std::filesystem::path path; ~Cleanup() { std::error_code e; std::filesystem::remove(path, e); } } cleanup{ path };
            const GameMemento source = make_restore_fixture();
            GameSaver{}.save(path, source);
            Game game(2, 2);
            game.restore_memento(source);
            auto event_log = std::make_shared<GameEventLog>();
            SignalBuffer output_capture;
            SignalBuffer log_capture;
            {
                StreamRedirect output_redirect(std::cout, &output_capture);
                StreamRedirect log_redirect(std::clog, &log_capture);
                ThreadSafeQueue<std::string> input_queue;
                ThreadSafeQueue<CommandRequest> command_queue;
                std::mutex output_mutex;
                GameFacade facade(game, event_log);
                GameThread game_thread(game, facade, event_log, command_queue,
                    output_mutex, std::chrono::milliseconds(60));
                CommandThread command_thread(input_queue, command_queue, facade,
                    [&game_thread] { game_thread.notify_command_arrival(); });
                game_thread.start();
                command_thread.start();
                require(input_queue.push("load \"" + path.string() + "\""), "Could not queue process-resume load");
                if (!output_capture.wait_for_occurrences("Field 5x5", 1, std::chrono::seconds(5)))
                {
                    command_thread.stop(); game_thread.stop();
                    throw std::runtime_error("Load command did not complete before process-resume check");
                }
                require(input_queue.push("status"), "Could not queue process-resume synchronization command");
                if (!output_capture.wait_for_occurrences("Field 5x5", 2, std::chrono::seconds(5)))
                {
                    command_thread.stop(); game_thread.stop();
                    throw std::runtime_error("Restored processes did not reach the next tick");
                }
                command_thread.stop();
                game_thread.stop();
            }
            const GameMemento resumed = game.create_memento();
            const auto worker = std::find_if(resumed.units.begin(), resumed.units.end(),
                [](const UnitData& unit) { return unit.object_id == 100; });
            const auto builder = std::find_if(resumed.units.begin(), resumed.units.end(),
                [](const UnitData& unit) { return unit.object_id == 107; });
            const auto lab = std::find_if(resumed.buildings.begin(), resumed.buildings.end(),
                [](const BuildingData& building) { return building.object_id == 3; });
            const auto construction = std::find_if(resumed.buildings.begin(), resumed.buildings.end(),
                [](const BuildingData& building) { return building.object_id == 4; });
            require(worker != resumed.units.end() && worker->worker.carried_resources.wood_amount > 25,
                "Gathering did not continue after load");
            require(builder != resumed.units.end() && builder->worker.current_task == WorkerTaskType::building,
                "Worker construction task was not restored");
            require(lab != resumed.buildings.end() && lab->laboratory.research_progress > 12,
                "Research did not continue after load");
            require(construction != resumed.buildings.end() && construction->construction_progress > 3,
                "Building construction did not continue after load");
            require(worker->position.x > 0 &&
                !resumed.progress.movement_tasks.empty(),
                "Movement did not continue after load");
        });
        run_case("load rejects missing and unknown-version files without changing the model", [] {
            const auto missing_path = std::filesystem::temp_directory_path() /
                (L"project5 missing load " + std::to_wstring(GetCurrentProcessId()) + L".gsv");
            const auto invalid_path = std::filesystem::temp_directory_path() /
                (L"project5 invalid-version " + std::to_wstring(GetCurrentProcessId()) + L".gsv");
            const auto corrupt_path = std::filesystem::temp_directory_path() /
                (L"project5 corrupt load " + std::to_wstring(GetCurrentProcessId()) + L".gsv");
            struct Cleanup { std::filesystem::path first, second, third; ~Cleanup() { std::error_code e; std::filesystem::remove(first, e); std::filesystem::remove(second, e); std::filesystem::remove(third, e); } } cleanup{ missing_path, invalid_path, corrupt_path };
            auto bytes = GameMementoCodec::encode_file(make_restore_fixture());
            bytes[12] = 99;
            write_bytes(invalid_path, bytes);
            bytes = GameMementoCodec::encode_file(make_restore_fixture());
            bytes.back() ^= 1;
            write_bytes(corrupt_path, bytes);

            Game game(2, 2);
            game.restore_memento(make_restore_fixture());
            const auto before = GameMementoCodec::encode_payload(game.create_memento());
            auto event_log = std::make_shared<GameEventLog>();
            GameFacade facade(game, event_log);
            SignalBuffer log_capture;
            StreamRedirect log_redirect(std::clog, &log_capture);
            for (const std::string& path : { missing_path.string(), invalid_path.string(), corrupt_path.string() })
            {
                CommandRequest request = facade.prepare_command("load \"" + path + "\"");
                require(request.type == CommandRequestType::game_command,
                    "Load parser rejected a valid quoted filename");
                bool changed = false, replaced = false;
                std::ostringstream output;
                require(facade.execute_command(std::move(request), output,
                    &changed, nullptr, &replaced), "Load error stopped the facade");
                require(!changed && !replaced && output.str().find("Load failed:") != std::string::npos,
                    "Load error was not reported clearly");
                require(GameMementoCodec::encode_payload(game.create_memento()) == before,
                    "Failed file load changed the existing game");
            }
        });
        run_case("save command supports quoted paths and does not redraw an idle game", [] {
            const auto path = std::filesystem::temp_directory_path() /
                (L"project5 save path with spaces " + std::to_wstring(GetCurrentProcessId()) + L".gsv");
            struct Cleanup { std::filesystem::path path; ~Cleanup() { std::error_code e; std::filesystem::remove(path, e); } } cleanup{ path };
            const GameMemento expected = make_idle_restore_fixture();
            Game game(2, 2); game.restore_memento(expected);
            auto event_log = std::make_shared<GameEventLog>();
            SignalBuffer output_capture; SignalBuffer log_capture;
            {
                StreamRedirect output_redirect(std::cout, &output_capture);
                StreamRedirect log_redirect(std::clog, &log_capture);
                ThreadSafeQueue<std::string> input_queue;
                ThreadSafeQueue<CommandRequest> command_queue;
                std::mutex output_mutex;
                GameFacade facade(game, event_log);
                GameThread game_thread(game, facade, event_log, command_queue,
                    output_mutex, std::chrono::milliseconds(80));
                CommandThread command_thread(input_queue, command_queue, facade,
                    [&game_thread] { game_thread.notify_command_arrival(); });
                game_thread.start(); command_thread.start();
                require(input_queue.push("save \"" + path.string() + "\""), "Could not queue quoted save command");
                if (!output_capture.wait_for_occurrences("Save completed: '" + path.string() + "'.", 1,
                    std::chrono::seconds(5)))
                {
                    command_thread.stop(); game_thread.stop();
                    throw std::runtime_error("Save callback did not report completion");
                }
                command_thread.stop(); game_thread.stop();
            }
            require(output_capture.occurrences("Field 5x5") == 0,
                "Save command caused a state redraw with no active processes");
            require(GameMementoCodec::encode_payload(GameLoader{}.load(path.string())) ==
                GameMementoCodec::encode_payload(game.create_memento()),
                "Saved state does not match the game at its tick boundary");
            require(log_capture.occurrences("[save] Save completed") == 1,
                "Save completion log was missing or duplicated");
        });
        run_case("repeated saves capture active processes and recover after a file error", [] {
            const auto first_path = std::filesystem::temp_directory_path() /
                (L"project5 active save one " + std::to_wstring(GetCurrentProcessId()) + L".gsv");
            const auto second_path = std::filesystem::temp_directory_path() /
                (L"project5 active save two " + std::to_wstring(GetCurrentProcessId()) + L".gsv");
            const auto bad_path = std::filesystem::temp_directory_path() /
                (L"project5 absent directory " + std::to_wstring(GetCurrentProcessId()) + L"\\save.gsv");
            struct Cleanup { std::filesystem::path a, b; ~Cleanup() { std::error_code e; std::filesystem::remove(a, e); std::filesystem::remove(b, e); } } cleanup{ first_path, second_path };
            Game game(2, 2); game.restore_memento(make_restore_fixture());
            auto event_log = std::make_shared<GameEventLog>();
            SignalBuffer output_capture; SignalBuffer log_capture;
            {
                StreamRedirect output_redirect(std::cout, &output_capture);
                StreamRedirect log_redirect(std::clog, &log_capture);
                ThreadSafeQueue<std::string> input_queue;
                ThreadSafeQueue<CommandRequest> command_queue;
                std::mutex output_mutex;
                GameFacade facade(game, event_log);
                GameThread game_thread(game, facade, event_log, command_queue,
                    output_mutex, std::chrono::milliseconds(500));
                CommandThread command_thread(input_queue, command_queue, facade,
                    [&game_thread] { game_thread.notify_command_arrival(); });
                game_thread.start(); command_thread.start();
                require(input_queue.push("save \"" + first_path.string() + "\""), "Could not queue first active save");
                require(input_queue.push("save \"" + bad_path.string() + "\""), "Could not queue failing save");
                require(input_queue.push("save \"" + second_path.string() + "\""), "Could not queue second active save");
                const bool second_saved = output_capture.wait_for_occurrences(
                    "Save completed: '" + second_path.string() + "'.", 1, std::chrono::seconds(5));
                const bool bad_save_reported = output_capture.wait_for_occurrences(
                    "Save failed for '" + bad_path.string() + "':", 1, std::chrono::seconds(1));
                if (!second_saved || !bad_save_reported)
                {
                    command_thread.stop(); game_thread.stop();
                    throw std::runtime_error("Save batch did not report each result. Output: " + output_capture.snapshot());
                }
                command_thread.stop(); game_thread.stop();
            }
            const auto first = GameLoader{}.load(first_path.string());
            const auto second = GameLoader{}.load(second_path.string());
            require(GameMementoCodec::encode_payload(first) == GameMementoCodec::encode_payload(second),
                "Save callbacks in one FIFO batch did not use the same consistent snapshot");
            require(GameMementoCodec::encode_payload(second) ==
                GameMementoCodec::encode_payload(game.create_memento()),
                "Saving changed game state or captured the wrong tick boundary");
            require(!second.progress.movement_tasks.empty(), "Movement was omitted from active save");
            require(std::any_of(second.units.begin(), second.units.end(), [](const UnitData& unit)
                { return unit.type == UnitType::worker && unit.worker.current_task != WorkerTaskType::none; }),
                "Worker task was omitted from active save");
            require(std::any_of(second.buildings.begin(), second.buildings.end(), [](const BuildingData& building)
                { return building.laboratory.research_in_progress; }),
                "Research was omitted from active save");
            require(log_capture.occurrences("[save] Save completed") == 2 &&
                log_capture.occurrences("[save] Save failed") == 1,
                "Save success/error logs were duplicated or missing");
        });
        run_case("save followed by load round-trips and pending save completes on quit", [] {
            const auto path = std::filesystem::temp_directory_path() /
                (L"project5 save then load " + std::to_wstring(GetCurrentProcessId()) + L".gsv");
            struct Cleanup { std::filesystem::path path; ~Cleanup() { std::error_code e; std::filesystem::remove(path, e); } } cleanup{ path };
            Game game(2, 2); game.restore_memento(make_idle_restore_fixture());
            auto event_log = std::make_shared<GameEventLog>();
            SignalBuffer output_capture; SignalBuffer log_capture;
            {
                StreamRedirect output_redirect(std::cout, &output_capture);
                StreamRedirect log_redirect(std::clog, &log_capture);
                ThreadSafeQueue<std::string> input_queue;
                ThreadSafeQueue<CommandRequest> command_queue;
                std::mutex output_mutex;
                GameFacade facade(game, event_log);
                GameThread game_thread(game, facade, event_log, command_queue,
                    output_mutex, std::chrono::milliseconds(80));
                CommandThread command_thread(input_queue, command_queue, facade,
                    [&game_thread] { game_thread.notify_command_arrival(); });
                game_thread.start(); command_thread.start();
                require(input_queue.push("save \"" + path.string() + "\""), "Could not queue round-trip save");
                if (!output_capture.wait_for_occurrences("Save completed: '" + path.string() + "'.", 1,
                    std::chrono::seconds(5)))
                {
                    command_thread.stop(); game_thread.stop();
                    throw std::runtime_error("Round-trip save did not complete");
                }
                require(input_queue.push("load \"" + path.string() + "\""), "Could not queue round-trip load");
                if (!output_capture.wait_for_occurrences("Field 5x5", 1, std::chrono::seconds(5)))
                {
                    command_thread.stop(); game_thread.stop();
                    throw std::runtime_error("Round-trip load did not complete");
                }
                command_thread.stop(); game_thread.stop();
            }
            require(GameMementoCodec::encode_payload(GameLoader{}.load(path.string())) ==
                GameMementoCodec::encode_payload(game.create_memento()),
                "save -> load did not restore the full saved state");
        });
        run_case("save callback completes when quit follows in the same FIFO batch", [] {
            const auto path = std::filesystem::temp_directory_path() /
                (L"project5 save before quit " + std::to_wstring(GetCurrentProcessId()) + L".gsv");
            struct Cleanup { std::filesystem::path path; ~Cleanup() { std::error_code e; std::filesystem::remove(path, e); } } cleanup{ path };
            Game game(2, 2); game.restore_memento(make_idle_restore_fixture());
            auto event_log = std::make_shared<GameEventLog>();
            SignalBuffer output_capture; SignalBuffer log_capture;
            {
                StreamRedirect output_redirect(std::cout, &output_capture);
                StreamRedirect log_redirect(std::clog, &log_capture);
                ThreadSafeQueue<std::string> input_queue;
                ThreadSafeQueue<CommandRequest> command_queue;
                std::mutex output_mutex;
                GameFacade facade(game, event_log);
                GameThread game_thread(game, facade, event_log, command_queue,
                    output_mutex, std::chrono::milliseconds(300));
                CommandThread command_thread(input_queue, command_queue, facade,
                    [&game_thread] { game_thread.notify_command_arrival(); });
                game_thread.start(); command_thread.start();
                require(input_queue.push("save \"" + path.string() + "\""), "Could not queue shutdown save");
                require(input_queue.push("quit"), "Could not queue quit after save");
                if (!output_capture.wait_for_occurrences("Save completed: '" + path.string() + "'.", 1,
                    std::chrono::seconds(5)))
                {
                    command_thread.stop(); game_thread.stop();
                    throw std::runtime_error("Pending save was dropped during quit");
                }
                command_thread.stop(); game_thread.stop();
            }
            require(GameMementoCodec::encode_payload(GameLoader{}.load(path.string())) ==
                GameMementoCodec::encode_payload(game.create_memento()),
                "Shutdown save did not contain the final consistent state");
        });
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return 1;
    }
}
