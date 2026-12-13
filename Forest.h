#pragma once

#include "Terrain.h"

class Forest : public Terrain
{
public:
    explicit Forest(COORD position)
        : Terrain(position)
    {
    }

    bool can_enter(const Unit& unit) const override;

    bool can_leave(const Unit& unit) const override;

    int get_defense_bonus(const Unit& unit) const override;

    char get_symbol() const override;
};
