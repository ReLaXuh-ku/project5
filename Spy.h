#pragma once

#include "Unit.h"
#include "IResourceContainer.h"

class Spy : public Unit
{
private:
    friend class Game;
    static constexpr int carry_capacity = 100;

    ResourceStorage stolen_resources;

public:
    Spy(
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

    int steal_resources(ICombatTarget& target);

    int get_stolen_amount(ResourceType type) const;
    int get_total_stolen_amount() const;
    int get_free_carry_capacity() const;

    const ResourceStorage& get_stolen_resources() const;
};
