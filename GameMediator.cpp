#include "GameMediator.h"

#include <algorithm>
#include <stdexcept>
#include <unordered_set>

bool GameMediator::subscribe(
    const std::shared_ptr<Observer>& observer
)
{
    if (observer == nullptr)
    {
        return false;
    }

    std::lock_guard<std::mutex> lock(observers_mutex);

    for (const auto& weak_observer : observers)
    {
        std::shared_ptr<Observer> current =
            weak_observer.lock();

        if (current != nullptr &&
            current.get() == observer.get())
        {
            return false;
        }
    }

    observers.push_back(observer);

    return true;
}

void GameMediator::unsubscribe(const Observer* observer)
{
    if (observer == nullptr)
    {
        return;
    }

    std::lock_guard<std::mutex> lock(observers_mutex);

    observers.erase(
        std::remove_if(
            observers.begin(),
            observers.end(),
            [observer](const std::weak_ptr<Observer>& weak_observer)
            {
                std::shared_ptr<Observer> current =
                    weak_observer.lock();

                return current == nullptr ||
                    current.get() == observer;
            }
        ),
        observers.end()
    );
}

void GameMediator::notify(const GameEvent& event)
{
    std::vector<std::shared_ptr<Observer>> current_observers;

    {
        std::lock_guard<std::mutex> lock(observers_mutex);

        for (auto iterator = observers.begin();
            iterator != observers.end();)
        {
            std::shared_ptr<Observer> observer =
                iterator->lock();

            if (observer == nullptr)
            {
                iterator = observers.erase(iterator);
            }
            else
            {
                current_observers.push_back(observer);
                ++iterator;
            }
        }
    }

    for (const auto& observer : current_observers)
    {
        observer->on_game_event(event);
    }
}

void GameMediator::remove_expired_observers()
{
    std::lock_guard<std::mutex> lock(observers_mutex);

    observers.erase(
        std::remove_if(
            observers.begin(),
            observers.end(),
            [](const std::weak_ptr<Observer>& observer)
            {
                return observer.expired();
            }
        ),
        observers.end()
    );
}

void GameMediator::replace_observers(
    const std::vector<const Observer*>& removed,
    const std::vector<std::shared_ptr<Observer>>& added
)
{
    std::lock_guard<std::mutex> lock(observers_mutex);
    std::unordered_set<const Observer*> removed_set(removed.begin(), removed.end());
    std::unordered_set<const Observer*> seen;
    std::vector<std::weak_ptr<Observer>> replacement;
    replacement.reserve(observers.size() + added.size());

    for (const auto& weak_observer : observers)
    {
        const std::shared_ptr<Observer> observer = weak_observer.lock();
        if (observer == nullptr || removed_set.count(observer.get()) != 0 ||
            !seen.insert(observer.get()).second)
            continue;
        replacement.push_back(observer);
    }

    for (const auto& observer : added)
    {
        if (observer == nullptr || !seen.insert(observer.get()).second)
            throw std::invalid_argument("Observer replacement contains a null or duplicate observer");
        replacement.push_back(observer);
    }

    observers.swap(replacement);
}
