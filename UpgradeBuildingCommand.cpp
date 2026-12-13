#include "UpgradeBuildingCommand.h"

#include "Game.h"

UpgradeBuildingCommand::UpgradeBuildingCommand(
    Game& game,
    int building_id,
    int worker_id,
    int wood_cost,
    int stone_cost,
    int required_work
)
    : game(game),
    building_id(building_id),
    worker_id(worker_id),
    cost(wood_cost, stone_cost),
    required_work(required_work)
{
}

bool UpgradeBuildingCommand::execute()
{
    return game.upgrade_building(
        building_id,
        worker_id,
        cost,
        required_work
    );
}
