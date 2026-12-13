#pragma once

#include "Unit.h"

class Bruiser : public Unit
{
public:
    Bruiser(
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
