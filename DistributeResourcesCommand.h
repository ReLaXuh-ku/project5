#pragma once

#include "Command.h"

class Game;

class DistributeResourcesCommand : public Command {
private:
    Game& game;
    int worker_id;

public:
    DistributeResourcesCommand(
        Game& game,
        int worker_id
    );

    bool execute() override;
};
