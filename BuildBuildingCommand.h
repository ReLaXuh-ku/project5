#pragma once

#include "Command.h"

class Game;
enum class BuildingType;

class BuildBuildingCommand : public Command {
private:
    Game& game;
    BuildingType building_type;
    int worker_id;
    int target_x;
    int target_y;

public:
    BuildBuildingCommand(
        Game& game,
        BuildingType building_type,
        int worker_id,
        int target_x,
        int target_y
    );

    bool execute() override;
};
