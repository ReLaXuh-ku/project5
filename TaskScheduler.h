#pragma once

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <atomic>
#include <mutex>
#include <thread>

enum class SchedulerMessageType
{
    tick,
    key_input
};

struct SchedulerMessage
{
    SchedulerMessageType type;
    std::uint64_t tick;
    int key;
};

class TaskScheduler
{
private:
    std::chrono::milliseconds tick_interval;

    std::mutex queue_mutex;
    std::condition_variable queue_condition;
    std::deque<SchedulerMessage> messages;

    std::mutex state_mutex;
    std::condition_variable state_condition;
    std::atomic<bool> stopping;
    bool active;
    std::thread timer_thread;

    void run();
    void post_message(const SchedulerMessage& message);

public:
    explicit TaskScheduler(
        std::chrono::milliseconds tick_interval =
            std::chrono::milliseconds(1000)
    );

    ~TaskScheduler();

    TaskScheduler(const TaskScheduler&) = delete;
    TaskScheduler& operator=(const TaskScheduler&) = delete;

    void set_active(bool active);
    void post_key_input(int key);
    bool wait_pop(SchedulerMessage& message);
    void stop();
};
