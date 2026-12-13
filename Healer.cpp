#include "Healer.h"

Healer::Healer(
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
        UnitType::healer,
        is_player
    )
{
}

std::shared_ptr<Unit> Healer::clone() const
{
    return std::make_shared<Healer>(*this);
}

void Healer::execute_action(ICombatTarget& target)
{
    (void)target;
}
