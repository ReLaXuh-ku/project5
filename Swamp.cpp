#include "Swamp.h"

#include "Unit.h"

bool Swamp::can_enter(const Unit& unit) const
{
    return true;
}

bool Swamp::can_leave(const Unit& unit) const
{
    return unit.get_speed_value() > 1;
}

int Swamp::get_defense_bonus(const Unit& unit) const
{
    return 0;
}

char Swamp::get_symbol() const
{
    return '~';
}
