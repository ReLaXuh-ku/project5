#pragma once

#include <Windows.h>

#include "ICombatTarget.h"
#include "attributes.h"
#include "BuildingType.h"
#include "BuildingState.h"
#include "GameMediator.h"

class Building : public ICombatTarget
{
private:
    friend class Game;

    int object_id;

protected:
    COORD position;

    Health health;
    Armor armor;

    bool is_player;

    BuildingType type;
    BuildingState state;

    int level;

    int construction_progress;
    int construction_required;

    int upgrade_progress;
    int upgrade_required;

    GameMediator& mediator;

protected:
    Building(
        GameMediator& mediator,
        COORD position,
        int health,
        int armor,
        BuildingType type,
        int level,
        BuildingState state,
        bool is_player = false
    );

    virtual void apply_upgrade_bonuses() = 0;

    void increase_max_health(int amount);
    void increase_armor(int amount);

public:
    virtual ~Building() = default;

    BuildingType get_type() const;
    BuildingState get_state() const;

    int get_level() const;

    int get_object_id() const;

    COORD get_position() const override;

    int get_health_value() const override;
    int get_max_health_value() const;
    int get_armor_value() const override;

    bool is_alive() const;
    bool is_destroyed() const;

    bool is_completed() const;
    bool is_upgrading() const;
    int get_construction_progress() const;
    int get_construction_required() const;

    bool start_construction(int required_work);
    void advance_construction(int work_amount);
    bool complete_construction();

    bool start_upgrade(int required_work);
    void advance_upgrade(int work_amount);
    bool complete_upgrade();

    void take_damage(int damage) override;
    void take_healing(int amount) override;

    virtual bool can_produce() const = 0;

    bool is_player_building() const;
};
