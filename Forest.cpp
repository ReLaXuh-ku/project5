#include "Forest.h"

#include "Unit.h"

bool Forest::can_enter(const Unit& unit) const
{
    return true;
}

bool Forest::can_leave(const Unit& unit) const
{
    return true;
}

int Forest::get_defense_bonus(const Unit& unit) const
{
    return 10;
}

char Forest::get_symbol() const
{
    return '#';
}
