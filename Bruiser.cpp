#include "Bruiser.h"

Bruiser::Bruiser(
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
        UnitType::bruiser,
        is_player
    )
{
}

std::shared_ptr<Unit> Bruiser::clone() const
{
    return std::make_shared<Bruiser>(*this);
}

void Bruiser::execute_action(ICombatTarget& target)
{
    perform_attack(target);
}
