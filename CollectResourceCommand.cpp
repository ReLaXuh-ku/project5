#include "CollectResourceCommand.h"

#include <Windows.h>
#include <limits>

#include "Game.h"

CollectResourceCommand::CollectResourceCommand(
    Game& game,
    int worker_id,
    ResourceType resource_type,
    int target_x,
    int target_y
)
    : game(game),
    worker_id(worker_id),
    resource_type(resource_type),
    target_x(target_x),
    target_y(target_y)
{
}

bool CollectResourceCommand::execute()
{
    if (target_x < 0 || target_y < 0 ||
        target_x > (std::numeric_limits<SHORT>::max)() ||
        target_y > (std::numeric_limits<SHORT>::max)())
    {
        return false;
    }

    return game.start_gathering(
        worker_id,
        resource_type,
        COORD{ static_cast<SHORT>(target_x), static_cast<SHORT>(target_y) }
    );
}
