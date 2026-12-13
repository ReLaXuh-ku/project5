#pragma once

#include "Command.h"

class Game;
enum class ResourceType;

class CollectResourceCommand : public Command {
private:
    Game& game;
    int worker_id;
    ResourceType resource_type;
    int target_x;
    int target_y;

public:
    CollectResourceCommand(
        Game& game,
        int worker_id,
        ResourceType resource_type,
        int target_x,
        int target_y
    );

    bool execute() override;
};
