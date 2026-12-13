#pragma once

#include "CommandRequest.h"
#include "ThreadSafeQueue.h"

#include <functional>
#include <string>
#include <thread>

class GameFacade;

class CommandThread
{
private:
    ThreadSafeQueue<std::string>& input_queue;
    ThreadSafeQueue<CommandRequest>& command_queue;
    GameFacade& facade;
    std::function<void()> notify_game_thread;
    std::thread worker;

    void run();

public:
    CommandThread(ThreadSafeQueue<std::string>& input_queue,
        ThreadSafeQueue<CommandRequest>& command_queue,
        GameFacade& facade,
        std::function<void()> notify_game_thread);
    ~CommandThread();

    CommandThread(const CommandThread&) = delete;
    CommandThread& operator=(const CommandThread&) = delete;

    void start();
    void join();
    void stop();
};
