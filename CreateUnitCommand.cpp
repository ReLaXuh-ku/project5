#include "CreateUnitCommand.h"

#include <Windows.h>
#include <limits>

#include "Game.h"

CreateUnitCommand::CreateUnitCommand(
    Game& game,
    int producer_building_id,
    UnitType unit_type,
    int spawn_x,
    int spawn_y
)
    : game(game),
    producer_building_id(producer_building_id),
    unit_type(unit_type),
    spawn_x(spawn_x),
    spawn_y(spawn_y)
{
}

bool CreateUnitCommand::execute()
{
    if (spawn_x < 0 || spawn_y < 0 ||
        spawn_x > (std::numeric_limits<SHORT>::max)() ||
        spawn_y > (std::numeric_limits<SHORT>::max)())
    {
        return false;
    }

    return game.create_unit(
        producer_building_id,
        unit_type,
        COORD{ static_cast<SHORT>(spawn_x), static_cast<SHORT>(spawn_y) }
    ) > 0;
}
