#include "Rock.h"

#include "Unit.h"
#include "UnitType.h"

bool Rock::can_enter(const Unit& unit) const
{
    return unit.get_type() == UnitType::samurai;
}

bool Rock::can_leave(const Unit& unit) const
{
    return true;
}

int Rock::get_defense_bonus(const Unit& unit) const
{
    return 0;
}

char Rock::get_symbol() const
{
    return '^';
}
