#include "Samurai.h"

Samurai::Samurai(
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
        UnitType::samurai,
        is_player
    )
{
}

std::shared_ptr<Unit> Samurai::clone() const
{
    return std::make_shared<Samurai>(*this);
}

void Samurai::execute_action(ICombatTarget& target)
{
    perform_attack(target);
}
