#include "TaskScheduler.h"

TaskScheduler::TaskScheduler(std::chrono::milliseconds tick_interval)
    : tick_interval(tick_interval.count() > 0
        ? tick_interval
        : std::chrono::milliseconds(1000)),
    queue_mutex(),
    queue_condition(),
    messages(),
    state_mutex(),
    state_condition(),
    stopping(false),
    active(false),
    timer_thread(&TaskScheduler::run, this)
{
}

TaskScheduler::~TaskScheduler()
{
    stop();
}

void TaskScheduler::run()
{
    std::uint64_t tick = 0;

    while (!stopping.load())
    {
        std::unique_lock<std::mutex> state_lock(state_mutex);
        state_condition.wait(
            state_lock,
            [this]() { return stopping.load() || active; }
        );

        if (stopping.load())
        {
            return;
        }

        const bool interrupted = state_condition.wait_for(
            state_lock,
            tick_interval,
            [this]() { return stopping.load() || !active; }
        );

        if (stopping.load())
        {
            return;
        }

        if (interrupted || !active)
        {
            continue;
        }

        state_lock.unlock();
        post_message(SchedulerMessage{
            SchedulerMessageType::tick,
            ++tick,
            0
        });
    }
}

void TaskScheduler::post_message(const SchedulerMessage& message)
{
    if (stopping.load())
    {
        return;
    }

    {
        std::lock_guard<std::mutex> lock(queue_mutex);
        messages.push_back(message);
    }

    queue_condition.notify_one();
}

void TaskScheduler::set_active(bool active)
{
    {
        std::lock_guard<std::mutex> lock(state_mutex);
        this->active = active;
    }

    state_condition.notify_all();
}

void TaskScheduler::post_key_input(int key)
{
    post_message(SchedulerMessage{
        SchedulerMessageType::key_input,
        0,
        key
    });
}

bool TaskScheduler::wait_pop(SchedulerMessage& message)
{
    std::unique_lock<std::mutex> lock(queue_mutex);
    queue_condition.wait(
        lock,
        [this]() { return !messages.empty() || stopping.load(); }
    );

    if (messages.empty())
    {
        return false;
    }

    message = messages.front();
    messages.pop_front();
    return true;
}

void TaskScheduler::stop()
{
    stopping.store(true);
    state_condition.notify_all();
    queue_condition.notify_all();

    if (timer_thread.joinable())
    {
        timer_thread.join();
    }
}
