#pragma once

#include "Command.h"

class Game;
enum class UnitType;

class CreateUnitCommand : public Command {
private:
    Game& game;
    int producer_building_id;
    UnitType unit_type;
    int spawn_x;
    int spawn_y;

public:
    CreateUnitCommand(
        Game& game,
        int producer_building_id,
        UnitType unit_type,
        int spawn_x,
        int spawn_y
    );

    bool execute() override;
};
