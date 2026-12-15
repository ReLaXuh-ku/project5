#include "GameSaver.h"

#include "GameMementoCodec.h"

#include <Windows.h>
#include <atomic>
#include <fstream>
#include <stdexcept>
#include <string>
#include <system_error>

namespace
{
    std::atomic<std::uint64_t> temporary_counter{ 0 };

    class TemporaryFileGuard
    {
        std::filesystem::path path;
        bool released = false;
    public:
        explicit TemporaryFileGuard(std::filesystem::path value) : path(std::move(value)) {}
        ~TemporaryFileGuard()
        {
            if (!released)
            {
                std::error_code error;
                std::filesystem::remove(path, error);
            }
        }
        void release() noexcept { released = true; }
    };
}

void GameSaver::save(const std::filesystem::path& target, const GameMemento& memento) const
{
    if (target.empty()) throw std::invalid_argument("Save target path is empty");
    if (target.extension() != L".gsv") throw std::invalid_argument("Save file extension must be .gsv");

    const std::vector<std::uint8_t> bytes = GameMementoCodec::encode_file(memento);
    const auto parent = target.has_parent_path() ? target.parent_path() : std::filesystem::current_path();
    const auto name = target.filename().wstring();
    const auto sequence = temporary_counter.fetch_add(1, std::memory_order_relaxed);
    const auto temporary = parent / (name + L".tmp." + std::to_wstring(GetCurrentProcessId()) + L"." + std::to_wstring(sequence));
    TemporaryFileGuard cleanup(temporary);

    {
        std::ofstream output(temporary, std::ios::binary | std::ios::out | std::ios::trunc);
        if (!output.is_open()) throw std::runtime_error("Could not open temporary save file for writing");
        for (const std::uint8_t byte : bytes)
            output.put(static_cast<char>(byte));
        if (!output) throw std::runtime_error("Failed while writing temporary save file");
        output.flush();
        if (!output) throw std::runtime_error("Failed to flush temporary save file");
        output.close();
        if (output.fail()) throw std::runtime_error("Failed to close temporary save file");
    }

    if (!MoveFileExW(temporary.c_str(), target.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
    {
        const DWORD error = GetLastError();
        throw std::system_error(static_cast<int>(error), std::system_category(), "Could not atomically replace save file");
    }
    cleanup.release();
}
