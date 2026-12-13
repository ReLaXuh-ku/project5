#include "Unit.h"

#include <optional>
#include <cstdlib>
#include <algorithm>
#include "EventType.h"
#include "GameEvent.h"

Unit::Unit(
    GameMediator& mediator,
    COORD position,
    int health,
    int armor,
    int attack,
    int range,
    int speed,
    UnitType type,
    bool is_player
)
    : object_id(0),
    mediator(mediator),
    position(position),
    health(health),
    armor(armor),
    attack(attack),
    range(range),
    speed(speed),
    type(type),
    is_player(is_player),
    death_logged(false),
    death_notified(false),
    terrain_armor_bonus(0)
{
}

Unit::Unit(const Unit& other)
    : object_id(0),
    mediator(other.mediator),
    position(other.position),
    health(other.health),
    armor(other.armor),
    attack(other.attack),
    range(other.range),
    speed(other.speed),
    type(other.type),
    is_player(other.is_player),
    death_logged(false),
    death_notified(false),
    terrain_armor_bonus(other.terrain_armor_bonus)
{
}

void Unit::perform_attack(ICombatTarget& target)
{
    if (!is_alive() || !can_attack(target.get_position()))
    {
        return;
    }

    target.take_damage(get_attack_value());
}

COORD Unit::get_position() const
{
    return position;
}

bool Unit::is_alive() const
{
    return !health.is_zero();
}

int Unit::get_object_id() const
{
    return object_id;
}

bool Unit::is_player_unit() const
{
    return is_player;
}

bool Unit::is_death_logged() const
{
    return death_logged;
}

void Unit::mark_death_logged()
{
    death_logged = true;
}

UnitType Unit::get_type() const
{
    return type;
}

int Unit::get_health_value() const
{
    return health.get_health();
}

int Unit::get_max_health_value() const
{
    return health.get_max_health();
}

int Unit::get_armor_value() const
{
    return armor.get_armor() + terrain_armor_bonus;
}

int Unit::get_attack_value() const
{
    return attack.get_damage();
}

int Unit::get_range_value() const
{
    return range.get_range();
}

int Unit::get_speed_value() const
{
    return speed.get_speed();
}

void Unit::increase_attack(int amount)
{
    attack.increase_damage(amount);
}

void Unit::increase_range(int amount)
{
    range.increase_range(amount);
}

void Unit::increase_max_health(int amount)
{
    health.increase_maximum(amount, false);
}

void Unit::set_terrain_armor_bonus(int amount)
{
    terrain_armor_bonus = amount > 0 ? amount : 0;
}

void Unit::remove_terrain_armor_bonus()
{
    terrain_armor_bonus = 0;
}

bool Unit::can_attack(COORD target_position) const
{
    if (!is_alive())
    {
        return false;
    }

    const int distance = (std::max)(
        std::abs(static_cast<int>(position.X) - target_position.X),
        std::abs(static_cast<int>(position.Y) - target_position.Y));

    return distance > 0 && distance <= range.get_range();
}

void Unit::take_damage(int damage)
{
    if (!is_alive() || damage <= 0)
    {
        return;
    }

    const int effective_armor =
        get_armor_value();

    const int actual_damage =
        damage > effective_armor
        ? damage - effective_armor
        : 0;

    health.decrease(actual_damage);

    if (health.is_zero() && !death_notified)
    {
        death_notified = true;

        GameEvent event(
            EventType::unit_died,
            type,
            is_player,
            position,
            object_id > 0
                ? std::optional<int>(object_id)
                : std::nullopt
        );

        mediator.notify(event);
    }
}

void Unit::take_healing(int amount)
{
    if (!is_alive() || amount <= 0)
    {
        return;
    }

    health.increase(amount);
}

bool Unit::can_move_to(COORD target_position) const
{
    if (!is_alive())
    {
        return false;
    }

    const int distance =
        std::abs(static_cast<int>(position.X) - target_position.X) +
        std::abs(static_cast<int>(position.Y) - target_position.Y);

    return distance > 0 && distance <= speed.get_speed();
}

void Unit::move_to(COORD new_position)
{
    if (can_move_to(new_position))
    {
        position = new_position;
    }
}
