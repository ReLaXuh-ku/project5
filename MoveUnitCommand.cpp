#include "MoveUnitCommand.h"

#include <Windows.h>
#include <limits>

#include "Game.h"

MoveUnitCommand::MoveUnitCommand(
    Game& game,
    int unit_id,
    int target_x,
    int target_y
)
    : game(game),
    unit_id(unit_id),
    target_x(target_x),
    target_y(target_y)
{
}

bool MoveUnitCommand::execute()
{
    if (target_x < 0 || target_y < 0 ||
        target_x > (std::numeric_limits<SHORT>::max)() ||
        target_y > (std::numeric_limits<SHORT>::max)())
    {
        return false;
    }

    return game.move_unit(
        unit_id,
        COORD{ static_cast<SHORT>(target_x), static_cast<SHORT>(target_y) }
    );
}
