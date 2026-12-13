#pragma once

#include "Command.h"
#include "ResourceCost.h"

class Game;

class UpgradeBuildingCommand : public Command {
private:
    Game& game;
    int building_id;
    int worker_id;
    ResourceCost cost;
    int required_work;

public:
    UpgradeBuildingCommand(
        Game& game,
        int building_id,
        int worker_id,
        int wood_cost,
        int stone_cost,
        int required_work
    );

    bool execute() override;
};
