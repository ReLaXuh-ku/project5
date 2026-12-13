#include "DistributeResourcesCommand.h"

#include "Game.h"

DistributeResourcesCommand::DistributeResourcesCommand(
    Game& game,
    int worker_id
)
    : game(game),
    worker_id(worker_id)
{
}

bool DistributeResourcesCommand::execute()
{
    return game.distribute_resources(worker_id) > 0;
}
