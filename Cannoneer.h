#pragma once

#include "Unit.h"

class Cannoneer : public Unit
{
public:
    Cannoneer(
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
