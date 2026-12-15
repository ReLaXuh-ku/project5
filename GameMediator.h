#pragma once

#include <memory>
#include <vector>
#include <mutex>

#include "Observer.h"

class Game;

class GameMediator
{
private:
    friend class Game;
    std::vector<std::weak_ptr<Observer>> observers;

    mutable std::mutex observers_mutex;

    void replace_observers(
        const std::vector<const Observer*>& removed,
        const std::vector<std::shared_ptr<Observer>>& added
    );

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
