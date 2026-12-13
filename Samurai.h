#pragma once

#include "Unit.h"

class Samurai : public Unit
{
public:
    Samurai(
        GameMediator& mediator,
        COORD position,
        int health,
        int armor,
        int attack,
        int range,
        int speed,
        bool is_player
    );

    std::shared_ptr<Unit> clone() const override;

    void execute_action(ICombatTarget& target) override;
};
