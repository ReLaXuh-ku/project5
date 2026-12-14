#pragma once

#include "Building.h"

class Hospital : public Building
{
private:
    friend class Game;
    int hospital_power;
    int hospital_power_upgrade_bonus;

    int health_upgrade_bonus;
    int armor_upgrade_bonus;

protected:
    void apply_upgrade_bonuses() override;

public:
    Hospital(
        GameMediator& mediator,
        COORD position,
        int health,
        int armor,
        int level,
        BuildingState state,
        int hospital_power,
        int hospital_power_upgrade_bonus,
        int health_upgrade_bonus,
        int armor_upgrade_bonus,
        bool is_player
    );

    bool can_produce() const override;

    int get_hospital_power() const;

    int calculate_healing(
        int healers_amount,
        int healer_attack
    ) const;

    int calculate_healing_from_total_attack(
        int total_healer_attack
    ) const;
};
