#include "TerrainProxy.h"

#include <utility>

#include "Unit.h"

TerrainProxy::TerrainProxy(std::unique_ptr<Terrain> terrain)
    : terrain(std::move(terrain))
{
}

bool TerrainProxy::can_enter(const Unit& unit) const
{
    if (!terrain)
    {
        return true;
    }

    return terrain->can_enter(unit);
}

bool TerrainProxy::can_leave(const Unit& unit) const
{
    if (!terrain)
    {
        return true;
    }

    return terrain->can_leave(unit);
}

int TerrainProxy::get_defense_bonus(const Unit& unit) const
{
    if (!terrain)
    {
        return 0;
    }

    return terrain->get_defense_bonus(unit);
}

char TerrainProxy::get_symbol() const
{
    if (!terrain)
    {
        return '*';
    }

    return terrain->get_symbol();
}

bool TerrainProxy::is_present() const
{
    return terrain != nullptr;
}

COORD TerrainProxy::get_position() const
{
    if (!terrain)
    {
        return COORD{ 0, 0 };
    }

    return terrain->get_position();
}
