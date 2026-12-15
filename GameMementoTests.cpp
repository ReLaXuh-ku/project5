#include "GameMementoTests.h"

#include "GameMementoCodec.h"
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
        m.map.width = 2; m.map.height = 1;
        CellData c; c.position = { 0, 0 }; c.terrain = { TerrainTypeData::forest, { 0, 0 } }; c.unit_id = 17;
        c.has_neutral_object = true; c.neutral_object = { NeutralObjectTypeData::trap, { 0, 0 }, true };
        m.map.cells.push_back(c);
        UnitData u; u.object_id = 17; u.type = UnitType::worker; u.is_player = true; u.position = { 0, 0 }; u.health = 81; u.maximum_health = 100; u.armor = 4; u.attack = 6; u.range = 1; u.speed = 2; u.death_logged = true;
        u.worker.carried_resources = { 100, 25, 3 }; u.worker.current_task = WorkerTaskType::gathering_wood; u.worker.task_target = { 1, 0 }; u.worker.task_progress = 25; u.worker.task_generation = 8;
        m.units.push_back(u);
        BuildingData b; b.object_id = 18; b.type = BuildingType::laboratory; b.position = { 1, 0 }; b.health = 900; b.maximum_health = 1000; b.armor = 9; b.state = BuildingState::active; b.level = 2;
        b.laboratory = { 20, 5, true, true, false, ResearchType::unlock_samurai, true, 12, 30, 7 };
        m.buildings.push_back(b);
        BuildingData base; base.object_id = 1; base.type = BuildingType::base; base.is_player = true; base.base.storage = { 2000, 100, 200 }; base.base.warehouse_ids = { 19 }; base.base.registered_unit_ids = { 17 }; base.base.registered_building_ids = { 18, 19 };
        m.buildings.push_back(base);
        m.progress = { 20, 1, 2, {}, { { 17, 9 }, { 24, 4 } } };
        MovementTaskData task; task.unit_id = 17; task.requested_target = { 10, 10 }; task.reachable_target = { 3, 4 }; task.route = { { 1, 0 }, { 2, 0 }, { 3, 0 } }; task.next_step = 1; task.generation = 9;
        m.progress.movement_tasks.push_back(task);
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
            GameMemento empty;
            const auto bytes = GameMementoCodec::encode_file(empty);
            const auto decoded = GameMementoCodec::decode_file(bytes.data(), bytes.size());
            require(decoded.map.cells.empty() && decoded.units.empty() && decoded.buildings.empty(), "Empty collections changed");
        });
        run_case("maximum permitted movement route", [] {
            GameMemento m;
            MovementTaskData task;
            task.route.resize(1000000, PositionData{ -1, 2 });
            m.progress.movement_tasks.push_back(std::move(task));
            const auto payload = GameMementoCodec::encode_payload(m);
            const auto decoded = GameMementoCodec::decode_payload(payload.data(), payload.size());
            require(decoded.progress.movement_tasks.front().route.size() == 1000000, "Maximum route count changed");
        });
        run_case("invalid enum and bool", [] {
            auto payload = GameMementoCodec::encode_payload(make_fixture());
            payload[42] = 0xff;
            expect_throw([&] { (void)GameMementoCodec::decode_payload(payload.data(), payload.size()); }, "Invalid enum accepted");
            payload = GameMementoCodec::encode_payload(make_fixture()); payload[43] = 2;
            expect_throw([&] { (void)GameMementoCodec::decode_payload(payload.data(), payload.size()); }, "Invalid bool accepted");
        });
        run_case("truncated file and collection limit", [] {
            auto bytes = GameMementoCodec::encode_file(make_fixture()); bytes.pop_back();
            expect_throw([&] { (void)GameMementoCodec::decode_file(bytes.data(), bytes.size()); }, "Truncated file accepted");
            auto payload = GameMementoCodec::encode_payload(GameMemento{}); put_u32(payload, 12, 1000001);
            expect_throw([&] { (void)GameMementoCodec::decode_payload(payload.data(), payload.size()); }, "Oversized collection accepted");
            auto oversized = GameMemento{};
            oversized.map.cells.resize(1000001);
            expect_throw([&] { (void)GameMementoCodec::encode_payload(oversized); }, "Encoder accepted oversized collection");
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
            GameSaver{}.save(path, GameMemento{});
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
