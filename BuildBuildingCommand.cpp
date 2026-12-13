#include "BuildBuildingCommand.h"

#include <Windows.h>
#include <limits>

#include "Game.h"

BuildBuildingCommand::BuildBuildingCommand(
    Game& game,
    BuildingType building_type,
    int worker_id,
    int target_x,
    int target_y
)
    : game(game),
    building_type(building_type),
    worker_id(worker_id),
    target_x(target_x),
    target_y(target_y)
{
}

bool BuildBuildingCommand::execute()
{
    if (target_x < 0 || target_y < 0 ||
        target_x > (std::numeric_limits<SHORT>::max)() ||
        target_y > (std::numeric_limits<SHORT>::max)())
    {
        return false;
    }

    return game.build_building(
        building_type,
        worker_id,
        COORD{ static_cast<SHORT>(target_x), static_cast<SHORT>(target_y) }
    ) > 0;
}
