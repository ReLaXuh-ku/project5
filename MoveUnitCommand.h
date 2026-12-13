#pragma once

#include "Command.h"

#include <memory>

class Game;

class MoveUnitCommand : public Command {
private:
    Game& game;
    int unit_id;
    int target_x;
    int target_y;

public:
    MoveUnitCommand(
        Game& game,
        int unit_id,
        int target_x,
        int target_y
    );

    bool execute() override;
};
