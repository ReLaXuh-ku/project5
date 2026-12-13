#include "Building.h"

#include <optional>

Building::Building(
    GameMediator& mediator,
    COORD position,
    int health,
    int armor,
    BuildingType type,
    int level,
    BuildingState state,
    bool is_player
)
    : object_id(0),
    position(position),
    health(health),
    armor(armor),
    is_player(is_player),
    type(type),
    state(state),
    level(level < 0 || level > 3 ? 0 : level),
    construction_progress(0),
    construction_required(0),
    upgrade_progress(0),
    upgrade_required(0),
    mediator(mediator)
{
    if (this->health.is_zero())
    {
        this->state = BuildingState::destroyed;
    }
    else if (this->level == 0)
    {
        this->state = BuildingState::under_construction;
    }
}

BuildingType Building::get_type() const
{
    return type;
}

BuildingState Building::get_state() const
{
    return state;
}

int Building::get_level() const
{
    return level;
}

int Building::get_object_id() const
{
    return object_id;
}

COORD Building::get_position() const
{
    return position;
}

int Building::get_health_value() const
{
    return health.get_health();
}

int Building::get_max_health_value() const
{
    return health.get_max_health();
}

int Building::get_armor_value() const
{
    return armor.get_armor();
}

bool Building::is_alive() const
{
    return state != BuildingState::destroyed &&
        !health.is_zero();
}

bool Building::is_destroyed() const
{
    return state == BuildingState::destroyed;
}

bool Building::is_completed() const
{
    return is_alive() &&
        state != BuildingState::under_construction;
}

bool Building::is_upgrading() const
{
    return is_alive() &&
        state == BuildingState::upgrading;
}

int Building::get_construction_progress() const
{
    return construction_progress;
}

int Building::get_construction_required() const
{
    return construction_required;
}

bool Building::start_construction(int required_work)
{
    if (!is_alive() ||
        state != BuildingState::under_construction ||
        level != 0 ||
        required_work <= 0 ||
        construction_required != 0)
    {
        return false;
    }

    construction_required = required_work;
    construction_progress = 0;

    GameEvent event(
        EventType::building_construction_started,
        is_player,
        type,
        level,
        position,
        object_id > 0
            ? std::optional<int>(object_id)
            : std::nullopt
    );

    mediator.notify(event);

    return true;
}

void Building::advance_construction(int work_amount)
{
    if (!is_alive() ||
        state != BuildingState::under_construction ||
        construction_required <= 0 ||
        work_amount <= 0)
    {
        return;
    }

    if (work_amount >= construction_required - construction_progress)
    {
        construction_progress = construction_required;
    }
    else
    {
        construction_progress += work_amount;
    }
}

bool Building::complete_construction()
{
    if (!is_alive() ||
        state != BuildingState::under_construction ||
        construction_required <= 0 ||
        construction_progress < construction_required)
    {
        return false;
    }

    level = 1;
    state = BuildingState::active;

    construction_progress = 0;
    construction_required = 0;

    GameEvent event(
        EventType::building_completed,
        is_player,
        type,
        level,
        position,
        object_id > 0
            ? std::optional<int>(object_id)
            : std::nullopt
    );

    mediator.notify(event);

    return true;
}

bool Building::start_upgrade(int required_work)
{
    if (!is_alive() ||
        state != BuildingState::active ||
        level < 1 ||
        level >= 3 ||
        required_work <= 0)
    {
        return false;
    }

    upgrade_required = required_work;
    upgrade_progress = 0;

    state = BuildingState::upgrading;

    return true;
}

void Building::advance_upgrade(int work_amount)
{
    if (!is_alive() ||
        state != BuildingState::upgrading ||
        upgrade_required <= 0 ||
        work_amount <= 0)
    {
        return;
    }

    if (work_amount >= upgrade_required - upgrade_progress)
    {
        upgrade_progress = upgrade_required;
    }
    else
    {
        upgrade_progress += work_amount;
    }
}

bool Building::complete_upgrade()
{
    if (!is_alive() ||
        state != BuildingState::upgrading ||
        upgrade_required <= 0 ||
        upgrade_progress < upgrade_required ||
        level >= 3)
    {
        return false;
    }

    apply_upgrade_bonuses();

    ++level;

    state = BuildingState::active;

    upgrade_progress = 0;
    upgrade_required = 0;

    GameEvent event(
        EventType::building_upgraded,
        is_player,
        type,
        level,
        position,
        object_id > 0
            ? std::optional<int>(object_id)
            : std::nullopt
    );

    mediator.notify(event);

    return true;
}

void Building::take_damage(int damage)
{
    if (!is_alive() || damage <= 0)
    {
        return;
    }

    int final_damage = armor.reduce_damage(damage);

    health.decrease(final_damage);

    if (health.is_zero())
    {
        state = BuildingState::destroyed;

        construction_progress = 0;
        construction_required = 0;

        upgrade_progress = 0;
        upgrade_required = 0;

        GameEvent event(
            EventType::building_destroyed,
            is_player,
            type,
            level,
            position,
            object_id > 0
                ? std::optional<int>(object_id)
                : std::nullopt
        );

        mediator.notify(event);
    }
}

void Building::take_healing(int amount)
{
    if (!is_alive() || amount <= 0)
    {
        return;
    }

    health.increase(amount);
}

void Building::increase_max_health(int amount)
{
    if (!is_alive() || amount <= 0)
    {
        return;
    }

    health.increase_maximum(amount);
}

void Building::increase_armor(int amount)
{
    if (!is_alive() || amount <= 0)
    {
        return;
    }

    armor.increase_armor(amount);
}

bool Building::is_player_building() const
{
    return is_player;
}
