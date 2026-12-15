#include <chrono>
#include <iostream>
#include <memory>
#include <mutex>
#include <string>

#include "Game.h"
#include "GameEventLog.h"
#include "GameFacade.h"
#include "CommandThread.h"
#include "GameThread.h"
#include "InputThread.h"
#include "ThreadSafeQueue.h"
#include "GameMementoTests.h"

int main(int argc, char* argv[])
{
    if (argc == 2 && std::string(argv[1]) == "--serialization-tests")
        return run_game_memento_tests();
    Game game;
    std::shared_ptr<GameEventLog> event_log =
        std::make_shared<GameEventLog>();

    GameFacade facade(game, event_log);

    ThreadSafeQueue<std::string> input_queue;
    ThreadSafeQueue<CommandRequest> command_queue;
    std::mutex output_mutex;

    GameThread game_thread(
        game, facade, event_log, command_queue, output_mutex,
        std::chrono::milliseconds(1000));
    CommandThread command_thread(
        input_queue, command_queue, facade,
        [&game_thread]() { game_thread.notify_command_arrival(); });
    InputThread input_thread(input_queue, output_mutex, { "help", "status" });

    game_thread.start();
    command_thread.start();
    input_thread.start();

    game_thread.join();
    input_thread.stop();
    command_thread.join();
    return game_thread.was_initialized() ? 0 : 1;
}
