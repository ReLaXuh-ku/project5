#pragma once

#include "Command.h"

class Game;

class CancelCollectionCommand : public Command {
private:
    Game& game;
    int worker_id;

public:
    CancelCollectionCommand(
        Game& game,
        int worker_id
    );

    bool execute() override;
};
