#pragma once

#include <memory>
#include <vector>
#include <mutex>

#include "Observer.h"

class GameMediator
{
private:
    std::vector<std::weak_ptr<Observer>> observers;

    mutable std::mutex observers_mutex;

public:
    GameMediator() = default;
    ~GameMediator() = default;

    GameMediator(const GameMediator&) = delete;
    GameMediator& operator=(const GameMediator&) = delete;

    bool subscribe(const std::shared_ptr<Observer>& observer);

    void unsubscribe(const Observer* observer);

    void notify(const GameEvent& event);

    void remove_expired_observers();
};
