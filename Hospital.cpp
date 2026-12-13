#include "Hospital.h"

#include <algorithm>
#include <limits>

Hospital::Hospital(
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
)
    : Building(
        mediator,
        position,
        health,
        armor,
        BuildingType::hospital,
        level,
        state,
        is_player
    ),
    hospital_power(
        hospital_power > 0 ? hospital_power : 0
    ),
    hospital_power_upgrade_bonus(
        hospital_power_upgrade_bonus > 0
        ? hospital_power_upgrade_bonus
        : 0
    ),
    health_upgrade_bonus(
        health_upgrade_bonus > 0 ? health_upgrade_bonus : 0
    ),
    armor_upgrade_bonus(
        armor_upgrade_bonus > 0 ? armor_upgrade_bonus : 0
    )
{
}

void Hospital::apply_upgrade_bonuses()
{
    increase_max_health(health_upgrade_bonus);
    increase_armor(armor_upgrade_bonus);

    long long new_power =
        static_cast<long long>(hospital_power) +
        hospital_power_upgrade_bonus;

    new_power = std::min(
        new_power,
        static_cast<long long>(std::numeric_limits<int>::max())
    );

    hospital_power = static_cast<int>(new_power);
}

bool Hospital::can_produce() const
{
    return false;
}

int Hospital::get_hospital_power() const
{
    return hospital_power;
}

int Hospital::calculate_healing(
    int healers_amount,
    int healer_attack
) const
{
    if (!is_alive() ||
        get_state() != BuildingState::active ||
        healers_amount < 0 ||
        healer_attack < 0)
    {
        return 0;
    }

    long long healing =
        static_cast<long long>(healers_amount) * healer_attack +
        hospital_power;

    healing = std::min(
        healing,
        static_cast<long long>(std::numeric_limits<int>::max())
    );

    return static_cast<int>(healing);
}

int Hospital::calculate_healing_from_total_attack(
    int total_healer_attack
) const
{
    if (!is_alive() ||
        get_state() != BuildingState::active ||
        total_healer_attack < 0)
    {
        return 0;
    }

    long long healing =
        static_cast<long long>(total_healer_attack) + hospital_power;

    healing = std::min(
        healing,
        static_cast<long long>(std::numeric_limits<int>::max())
    );

    return static_cast<int>(healing);
}
