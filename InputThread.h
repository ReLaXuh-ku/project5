#pragma once

#include "ThreadSafeQueue.h"

#include <Windows.h>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

class InputThread
{
private:
    ThreadSafeQueue<std::string>& input_queue;
    std::mutex& output_mutex;
    std::vector<std::string> initial_lines;
    HANDLE stop_event;
    std::thread worker;

    void run();

public:
    InputThread(ThreadSafeQueue<std::string>& input_queue,
        std::mutex& output_mutex,
        std::vector<std::string> initial_lines = {});
    ~InputThread();

    InputThread(const InputThread&) = delete;
    InputThread& operator=(const InputThread&) = delete;

    void start();
    void stop();
    void join();
};
