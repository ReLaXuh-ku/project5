#pragma once

#include "Command.h"

class Game;

class HealCommand : public Command {
private:
    Game& game;
    int hospital_id;

public:
    HealCommand(
        Game& game,
        int hospital_id
    );

    bool execute() override;
};
