#include "BaseFactory.h"

std::shared_ptr<Base> BaseFactory::create_base(
    GameMediator& mediator,
    COORD position,
    bool is_player
) const
{
    auto base = std::make_shared<Base>(
        mediator,
        position,
        2000,                       // health
        15,                         // armor
        1,                          // initial level
        BuildingState::active,
        500,                        // initial resource capacity
        300,                        // capacity per level
        200,                        // health upgrade bonus
        5,                          // armor upgrade bonus
        4,                          // initial maximum buildings
        6,                          // initial maximum units
        2,                          // additional buildings per level
        3,                          // additional units per level
        0,                          // units are registered by Game
        is_player
    );

    mediator.subscribe(base);

    return base;
}
