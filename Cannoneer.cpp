#include "Cannoneer.h"

Cannoneer::Cannoneer(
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
        UnitType::cannoneer,
        is_player
    )
{
}

std::shared_ptr<Unit> Cannoneer::clone() const
{
    return std::make_shared<Cannoneer>(*this);
}

void Cannoneer::execute_action(ICombatTarget& target)
{
    perform_attack(target);
}
