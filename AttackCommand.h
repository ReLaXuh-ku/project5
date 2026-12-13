#pragma once

#include "Command.h"

class Game;

class AttackCommand : public Command {
private:
    Game& game;
    int attacker_id;
    int target_id;

public:
    AttackCommand(
        Game& game,
        int attacker_id,
        int target_id
    );

    bool execute() override;
};
