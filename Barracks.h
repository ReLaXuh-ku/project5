#pragma once

#include "Building.h"
#include "Unit.h"

class Barracks : public Building
{
private:
    friend class Game;
    int health_upgrade_bonus;
    int armor_upgrade_bonus;

protected:
    void apply_upgrade_bonuses() override;

public:
    Barracks(
        GameMediator& mediator,
        COORD position,
        int health,
        int armor,
        int level,
        BuildingState state,
        int health_upgrade_bonus,
        int armor_upgrade_bonus,
        bool is_player
    );

    bool can_produce() const override;

    bool can_produce_unit(UnitType unit_type) const;
};
