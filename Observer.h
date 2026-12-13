#pragma once

#include "GameEvent.h"

class Observer
{
public:
    virtual ~Observer() = default;

    virtual void on_game_event(const GameEvent& event) = 0;
};
