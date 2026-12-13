#include "Soldier.h"

Soldier::Soldier(
    GameMediator& mediator,
    COORD position,
    int health,
    int armor,
    int attack,
    int range,
    int speed,
    bool is_player
)
    : Unit(
        mediator,
        position,
        health,
        armor,
        attack,
        range,
        speed,
        UnitType::soldier,
        is_player
    )
{
}

std::shared_ptr<Unit> Soldier::clone() const
{
    return std::make_shared<Soldier>(*this);
}

void Soldier::execute_action(ICombatTarget& target)
{
    perform_attack(target);
}
