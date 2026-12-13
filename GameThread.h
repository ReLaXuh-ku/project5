#pragma once

#include "CommandRequest.h"
#include "ThreadSafeQueue.h"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <memory>

class Game;
class GameFacade;
class GameEventLog;

class GameThread
{
private:
    Game& game;
    GameFacade& facade;
    std::shared_ptr<GameEventLog> event_log;
    ThreadSafeQueue<CommandRequest>& command_queue;
    std::mutex& output_mutex;
    std::chrono::milliseconds tick_interval;

    std::mutex tick_mutex;
    std::condition_variable tick_condition;
    std::atomic<bool> stopping;
    std::atomic<bool> initialization_succeeded;
    std::thread worker;

    void run();

public:
    GameThread(Game& game, GameFacade& facade,
        std::shared_ptr<GameEventLog> event_log,
        ThreadSafeQueue<CommandRequest>& command_queue,
        std::mutex& output_mutex,
        std::chrono::milliseconds tick_interval);
    ~GameThread();

    GameThread(const GameThread&) = delete;
    GameThread& operator=(const GameThread&) = delete;

    void start();
    void join();
    void stop();
    void notify_command_arrival();
    bool was_initialized() const;
};
