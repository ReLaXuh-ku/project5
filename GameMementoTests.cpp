#include "GameMementoTests.h"

#include "GameMementoCodec.h"
#include "GameLoader.h"
#include "GameSaver.h"

#include <Windows.h>
#include <array>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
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
        u.worker.carried_resources = { 100, 25, 3 }; u.worker.current_task = WorkerTaskType::gathering_wood; u.worker.task_target = { 1, 0 }; u.worker.task_progress = 25; u.worker.task_generation = 8;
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
        });
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return 1;
    }
}
