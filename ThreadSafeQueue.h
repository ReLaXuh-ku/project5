#pragma once

#include <condition_variable>
#include <deque>
#include <mutex>
#include <vector>
#include <utility>

template <typename T>
class ThreadSafeQueue
{
private:
    mutable std::mutex mutex;
    std::condition_variable condition;
    std::deque<T> items;
    bool closed;

public:
    ThreadSafeQueue()
        : mutex(), condition(), items(), closed(false)
    {
    }

    ThreadSafeQueue(const ThreadSafeQueue&) = delete;
    ThreadSafeQueue& operator=(const ThreadSafeQueue&) = delete;

    bool push(T item)
    {
        {
            std::lock_guard<std::mutex> lock(mutex);
            if (closed)
            {
                return false;
            }
            items.push_back(std::move(item));
        }
        condition.notify_one();
        return true;
    }

    bool wait_pop(T& item)
    {
        std::unique_lock<std::mutex> lock(mutex);
        condition.wait(lock, [this]() { return closed || !items.empty(); });
        if (items.empty())
        {
            return false;
        }
        item = std::move(items.front());
        items.pop_front();
        return true;
    }

    bool try_pop(T& item)
    {
        std::lock_guard<std::mutex> lock(mutex);
        if (items.empty())
        {
            return false;
        }
        item = std::move(items.front());
        items.pop_front();
        return true;
    }

    std::vector<T> take_pending()
    {
        std::lock_guard<std::mutex> lock(mutex);
        std::vector<T> pending;
        pending.reserve(items.size());
        while (!items.empty())
        {
            pending.push_back(std::move(items.front()));
            items.pop_front();
        }
        return pending;
    }

    void close()
    {
        {
            std::lock_guard<std::mutex> lock(mutex);
            closed = true;
        }
        condition.notify_all();
    }

    bool is_closed_and_empty() const
    {
        std::lock_guard<std::mutex> lock(mutex);
        return closed && items.empty();
    }
};
