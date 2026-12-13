#pragma once

#include <Windows.h>

class Unit;

class Terrain
{
protected:
    COORD position;

public:
    explicit Terrain(COORD position)
        : position(position)
    {
    }

    virtual ~Terrain() = default;

    COORD get_position() const
    {
        return position;
    }

    virtual bool can_enter(const Unit& unit) const = 0;
    virtual bool can_leave(const Unit& unit) const = 0;

    virtual int get_defense_bonus(const Unit& unit) const = 0;

    virtual char get_symbol() const = 0;
};
