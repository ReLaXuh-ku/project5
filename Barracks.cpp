#include "Barracks.h"

Barracks::Barracks(
    GameMediator& mediator,
    COORD position,
    int health,
    int armor,
    int level,
    BuildingState state,
    int health_upgrade_bonus,
    int armor_upgrade_bonus,
    bool is_player
)
    : Building(
        mediator,
        position,
        health,
        armor,
        BuildingType::barracks,
        level,
        state,
        is_player
    ),
    health_upgrade_bonus(
        health_upgrade_bonus > 0 ? health_upgrade_bonus : 0
    ),
    armor_upgrade_bonus(
        armor_upgrade_bonus > 0 ? armor_upgrade_bonus : 0
    )
{
}

void Barracks::apply_upgrade_bonuses()
{
    increase_max_health(health_upgrade_bonus);
    increase_armor(armor_upgrade_bonus);
}

bool Barracks::can_produce() const
{
    return is_alive() &&
        get_state() == BuildingState::active &&
        get_level() >= 1;
}

bool Barracks::can_produce_unit(UnitType unit_type) const
{
    if (!can_produce())
    {
        return false;
    }

    switch (unit_type)
    {
    case UnitType::bruiser:
    case UnitType::worker:
        return get_level() >= 1;

    case UnitType::soldier:
    case UnitType::spy:
        return get_level() >= 2;

    case UnitType::healer:
        return get_level() >= 3;

    default:
        return false;
    }
}
