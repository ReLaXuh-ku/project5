#include "GameThread.h"

#include "Game.h"
#include "Base.h"
#include "GameEventLog.h"
#include "GameFacade.h"
#include "Laboratory.h"
#include "LogErrorReporter.h"
#include "GameSaver.h"
#include "LogEvent.h"
#include "Worker.h"

#include <iostream>
#include <cstdint>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

#include <Windows.h>

namespace
{
    using ProcessSnapshot = std::vector<std::pair<int, std::uint64_t>>;
    using MovementSnapshot = std::vector<std::pair<int, std::uint64_t>>;

    class ConsoleStateRenderer
    {
    private:
        HANDLE output_handle;
        bool cursor_supported;

    public:
        ConsoleStateRenderer()
            : output_handle(GetStdHandle(STD_OUTPUT_HANDLE)),
            cursor_supported(false)
        {
            DWORD mode = 0;
            cursor_supported = output_handle != nullptr &&
                output_handle != INVALID_HANDLE_VALUE &&
                GetConsoleMode(output_handle, &mode) != 0;
        }

        void render(const std::string& text, std::ostream& output)
        {
            if (!cursor_supported)
            {
                output << text << std::flush;
                return;
            }

            output.flush();
            CONSOLE_SCREEN_BUFFER_INFO info{};
            if (!GetConsoleScreenBufferInfo(output_handle, &info))
            {
                cursor_supported = false;
                output << text << std::flush;
                return;
            }

            const SMALL_RECT window = info.srWindow;
            const DWORD width = static_cast<DWORD>(
                window.Right - window.Left + 1);
            for (SHORT row = window.Top; row <= window.Bottom; ++row)
            {
                const COORD start{ window.Left, row };
                DWORD written = 0;
                if (!FillConsoleOutputCharacterA(
                    output_handle, ' ', width, start, &written) ||
                    !FillConsoleOutputAttribute(
                        output_handle, info.wAttributes, width, start, &written))
                {
                    cursor_supported = false;
                    output << text << std::flush;
                    return;
                }
            }

            if (!SetConsoleCursorPosition(
                output_handle, COORD{ window.Left, window.Top }))
            {
                cursor_supported = false;
                output << text << std::flush;
                return;
            }

            output << text << std::flush;
        }
    };
    ProcessSnapshot snapshot_workers(Game& game)
    {
        ProcessSnapshot snapshot;
        for (int id : game.get_unit_ids())
        {
            std::shared_ptr<Worker> worker =
                std::dynamic_pointer_cast<Worker>(game.get_unit(id));
            if (worker != nullptr && worker->is_alive() && worker->is_busy())
            {
                snapshot.emplace_back(id, worker->get_task_generation());
            }
        }
        return snapshot;
    }

    ProcessSnapshot snapshot_research(Game& game)
    {
        ProcessSnapshot snapshot;
        for (int id : game.get_building_ids())
        {
            std::shared_ptr<Laboratory> lab =
                std::dynamic_pointer_cast<Laboratory>(game.get_building(id));
            if (lab != nullptr && lab->is_alive() && lab->is_researching())
            {
                snapshot.emplace_back(id, lab->get_research_generation());
            }
        }
        return snapshot;
    }

    std::vector<std::string> process_timer_tick(
        Game& game,
        const ProcessSnapshot& worker_snapshot,
        const ProcessSnapshot& research_snapshot,
        const MovementSnapshot& movement_snapshot,
        bool& state_changed)
    {
        std::vector<std::string> notifications;

        for (const auto& entry : worker_snapshot)
        {
            const int unit_id = entry.first;
            std::shared_ptr<Worker> worker =
                std::dynamic_pointer_cast<Worker>(game.get_unit(unit_id));
            if (worker == nullptr || !worker->is_alive() || !worker->is_busy() ||
                worker->get_task_generation() != entry.second)
            {
                continue;
            }

            state_changed = game.advance_worker_task(unit_id, 1) || state_changed;
            if (!worker->is_busy())
            {
                notifications.push_back(
                    "Worker #" + std::to_string(unit_id) + " finished its task.");
            }
        }

        for (const auto& entry : research_snapshot)
        {
            const int building_id = entry.first;
            std::shared_ptr<Laboratory> laboratory =
                std::dynamic_pointer_cast<Laboratory>(
                    game.get_building(building_id));
            if (laboratory == nullptr || !laboratory->is_alive() ||
                !laboratory->is_researching() ||
                laboratory->get_research_generation() != entry.second)
            {
                continue;
            }

            state_changed = game.advance_research(building_id, 1) || state_changed;
            if (!laboratory->is_researching())
            {
                notifications.push_back(
                    "Laboratory #" + std::to_string(building_id) +
                    " finished its research.");
            }
        }

        for (const auto& entry : movement_snapshot)
        {
            std::string notification;
            const bool movement_changed = game.advance_unit_movement(
                entry.first, entry.second, notification);
            state_changed = movement_changed || state_changed;
            if (!notification.empty())
            {
                notifications.push_back(std::move(notification));
            }
        }

        return notifications;
    }
}

GameThread::GameThread(
    Game& game,
    GameFacade& facade,
    std::shared_ptr<GameEventLog> event_log,
    ThreadSafeQueue<CommandRequest>& command_queue,
    std::mutex& output_mutex,
    std::chrono::milliseconds tick_interval
)
    : game(game),
    facade(facade),
    event_log(std::move(event_log)),
    command_queue(command_queue),
    output_mutex(output_mutex),
    tick_interval(tick_interval.count() > 0
        ? tick_interval : std::chrono::milliseconds(1000)),
    tick_mutex(),
    tick_condition(),
    stopping(false),
    initialization_succeeded(false),
    worker(),
    snapshot_request_mutex(),
    snapshot_requests()
{
}

GameThread::~GameThread()
{
    stop();
}

void GameThread::start()
{
    if (!worker.joinable())
    {
        worker = std::thread(&GameThread::run, this);
    }
}

void GameThread::join()
{
    if (worker.joinable())
    {
        worker.join();
    }
}

void GameThread::stop()
{
    {
        std::lock_guard<std::mutex> lock(snapshot_request_mutex);
        stopping.store(true);
    }
    tick_condition.notify_all();
    join();
}

void GameThread::notify_command_arrival()
{
    tick_condition.notify_all();
}

bool GameThread::was_initialized() const
{
    return initialization_succeeded.load();
}

bool GameThread::request_memento(std::function<void(GameMemento)> callback,
    std::function<void(const std::string&)> error_callback)
{
    if (!callback)
        return false;
    {
        std::lock_guard<std::mutex> lock(snapshot_request_mutex);
        if (stopping.load() || !initialization_succeeded.load()) return false;
        snapshot_requests.push_back(MementoRequest{
            std::move(callback), std::move(error_callback) });
    }
    tick_condition.notify_all();
    return true;
}

bool GameThread::has_pending_memento_requests()
{
    std::lock_guard<std::mutex> lock(snapshot_request_mutex);
    return !snapshot_requests.empty();
}

void GameThread::process_memento_requests()
{
    std::vector<MementoRequest> requests;
    {
        std::lock_guard<std::mutex> lock(snapshot_request_mutex);
        requests.swap(snapshot_requests);
    }
    if (requests.empty()) return;

    GameMemento memento;
    try
    {
        memento = game.create_memento();
    }
    catch (const std::exception& error)
    {
        for (auto& request : requests)
        {
            try
            {
                if (request.error_callback) request.error_callback(error.what());
                else report_log_error("GameThread snapshot", error.what());
            }
            catch (...) { report_log_error("GameThread snapshot error callback", "callback failed"); }
        }
        return;
    }

    for (auto& request : requests)
    {
        try
        {
            request.callback(memento);
        }
        catch (const std::exception& error)
        {
            try
            {
                if (request.error_callback) request.error_callback(error.what());
                else report_log_error("GameThread snapshot callback", error.what());
            }
            catch (...) { report_log_error("GameThread snapshot error callback", "callback failed"); }
        }
        catch (...)
        {
            try
            {
                if (request.error_callback) request.error_callback("unexpected callback error");
                else report_log_error("GameThread snapshot callback", "unexpected exception");
            }
            catch (...) { report_log_error("GameThread snapshot error callback", "callback failed"); }
        }
    }
}

void GameThread::schedule_save(std::string filename)
{
    const auto report_result = [this, filename](bool succeeded,
        const std::string& detail)
    {
        const std::string message = succeeded
            ? "Save completed: '" + filename + "'."
            : "Save failed for '" + filename + "': " + detail;
        try
        {
            game.get_log_mediator().notify(LogEvent(
                succeeded ? LogLevel::info : LogLevel::error,
                LogSource::save, message));
        }
        catch (const std::exception& error)
        {
            report_log_error("GameThread save logging", error.what());
        }
        std::lock_guard<std::mutex> output_lock(output_mutex);
        std::cout << message << "\n> " << std::flush;
    };

    const bool accepted = request_memento(
        [this, filename, report_result](GameMemento memento)
        {
            try
            {
                GameSaver{}.save(std::filesystem::path(filename), memento);
                report_result(true, {});
            }
            catch (const std::exception& error)
            {
                report_result(false, error.what());
            }
            catch (...)
            {
                report_result(false, "unexpected file write error");
            }
        },
        [report_result](const std::string& error)
        {
            report_result(false, "could not create game snapshot: " + error);
        });
    if (!accepted)
        throw std::runtime_error("GameThread is stopping and cannot queue a save");
}

void GameThread::run()
{
    ConsoleStateRenderer state_renderer;
    try
    {
    if (event_log == nullptr || !game.subscribe_observer(event_log))
    {
        std::lock_guard<std::mutex> output_lock(output_mutex);
        std::cout << "Could not subscribe the event log.\n";
        command_queue.close();
        return;
    }

    std::shared_ptr<Base> existing_player_base = game.get_base(true);
    std::shared_ptr<Base> existing_enemy_base = game.get_base(false);
    int player_base_id = existing_player_base == nullptr
        ? 0 : existing_player_base->get_object_id();
    int enemy_base_id = existing_enemy_base == nullptr
        ? 0 : existing_enemy_base->get_object_id();
    if (player_base_id == 0 && enemy_base_id == 0)
    {
        player_base_id = game.create_base(COORD{ 1, 1 }, true);
        enemy_base_id = game.create_base(COORD{ 18, 18 }, false);
    }
    if (player_base_id <= 0 || enemy_base_id <= 0)
    {
        std::lock_guard<std::mutex> output_lock(output_mutex);
        std::cout << "Could not initialize both bases on the field.\n";
        command_queue.close();
        return;
    }
    initialization_succeeded.store(true);
    {
        std::lock_guard<std::mutex> output_lock(output_mutex);
        std::cout << "Strategy game demo. Player base ID: " << player_base_id
            << ", enemy base ID: " << enemy_base_id << ".\n";
    }

    auto next_tick = std::chrono::steady_clock::now() + tick_interval;
    std::unique_lock<std::mutex> tick_lock(tick_mutex);

    while (!stopping.load())
    {
        tick_condition.wait_until(
            tick_lock,
            next_tick,
            [this]() { return stopping.load(); });
        if (stopping.load())
        {
            break;
        }

        tick_lock.unlock();

        std::vector<CommandRequest> requests = command_queue.take_pending();
        const ProcessSnapshot worker_snapshot = snapshot_workers(game);
        const ProcessSnapshot research_snapshot = snapshot_research(game);
        const MovementSnapshot movement_snapshot = game.get_movement_snapshot();

        bool continue_running = true;
        bool state_changed = false;
        bool status_requested = false;
        bool state_replaced = false;
        std::vector<std::string> notifications;
        for (CommandRequest& request : requests)
        {
            std::lock_guard<std::mutex> output_lock(output_mutex);
            if (!facade.execute_command(
                std::move(request), std::cout, &state_changed,
                &status_requested, &state_replaced,
                [this](std::string filename)
                {
                    schedule_save(std::move(filename));
                }))
            {
                stopping.store(true);
                continue_running = false;
                break;
            }
        }

        if (!state_replaced && ((continue_running && !stopping.load()) ||
            has_pending_memento_requests()))
        {
            notifications = process_timer_tick(
                game, worker_snapshot, research_snapshot, movement_snapshot,
                state_changed);
        }
        process_memento_requests();

        if (status_requested ||
            (continue_running && state_changed && !stopping.load()))
        {
            std::lock_guard<std::mutex> output_lock(output_mutex);
            std::ostringstream state_output;
            facade.print_current_status(state_output);
            state_renderer.render(state_output.str(), std::cout);
            if (!notifications.empty())
            {
                for (const std::string& notification : notifications)
                {
                    std::cout << notification << '\n';
                }
            }
            std::cout << "> " << std::flush;
        }
        else if (!notifications.empty())
        {
            std::lock_guard<std::mutex> output_lock(output_mutex);
            for (const std::string& notification : notifications)
            {
                std::cout << notification << '\n';
            }
            std::cout << "> " << std::flush;
        }

        if (!stopping.load() && command_queue.is_closed_and_empty())
        {
            stopping.store(true);
        }

        tick_lock.lock();
        next_tick = std::chrono::steady_clock::now() + tick_interval;
    }
    process_memento_requests();
    }
    catch (const std::exception& error)
    {
        report_log_error("GameThread", error.what());
        command_queue.close();
        stopping.store(true);
    }
    catch (...)
    {
        report_log_error("GameThread", "unexpected game thread exception");
        command_queue.close();
        stopping.store(true);
    }
    process_memento_requests();
}
