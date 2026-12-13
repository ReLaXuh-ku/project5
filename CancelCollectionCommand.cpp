#include "CancelCollectionCommand.h"

#include "Game.h"

CancelCollectionCommand::CancelCollectionCommand(
    Game& game,
    int worker_id
)
    : game(game),
    worker_id(worker_id)
{
}

bool CancelCollectionCommand::execute()
{
    return game.cancel_worker_task(worker_id);
}
