#pragma once

#include <Windows.h>
#include <memory>

#include "attributes.h"
#include "ICombatTarget.h"
#include "GameMediator.h"
#include "UnitType.h"

struct GameMemento;

class Unit : public ICombatTarget
{
private:
    friend class Game;

    int object_id;

protected:
    GameMediator& mediator;

    COORD position;

    Health health;
    Armor armor;
    Attack attack;
    AttackRange range;
    Speed speed;

    UnitType type;
    bool is_player;

    bool death_logged;
    bool death_notified;

    int terrain_armor_bonus;

    void perform_attack(ICombatTarget& target);

public:
    Unit(
        GameMediator& mediator,
        COORD position,
        int health,
        int armor,
        int attack,
        int range,
        int speed,
        UnitType type,
        bool is_player = false
    );

    Unit(const Unit& other);

    ~Unit() override = default;

    COORD get_position() const override;

    bool is_alive() const;

    int get_object_id() const;

    bool is_player_unit() const;

    bool is_death_logged() const;
    void mark_death_logged();

    UnitType get_type() const;

    virtual std::shared_ptr<Unit> clone() const = 0;

    int get_health_value() const override;
    int get_max_health_value() const;
    int get_armor_value() const override;

    int get_attack_value() const;
    int get_range_value() const;
    int get_speed_value() const;

    void increase_attack(int amount);
    void increase_range(int amount);

    void increase_max_health(int amount);

    void set_terrain_armor_bonus(int amount);
    void remove_terrain_armor_bonus();

    bool can_attack(COORD target_position) const;

    void take_damage(int damage) override;
    void take_healing(int amount) override;

    virtual void execute_action(ICombatTarget& target) = 0;

    bool can_move_to(COORD target_position) const;
    void move_to(COORD new_position);
};
