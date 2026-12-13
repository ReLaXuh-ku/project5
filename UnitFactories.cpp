#include "UnitFactories.h"

#include <algorithm>

#include "Bruiser.h"
#include "Soldier.h"
#include "Spy.h"
#include "Worker.h"
#include "Healer.h"
#include "Cannoneer.h"
#include "Samurai.h"

namespace
{
    int calculate_health(
        int base_health,
        const PlayerUpgrades& upgrades
    )
    {
        return base_health + (std::max)(0, upgrades.unit_health_bonus);
    }
}

std::shared_ptr<Unit> BruiserFactory::create_unit(
    GameMediator& mediator,
    COORD position,
    bool is_player,
    const PlayerUpgrades& upgrades
) const
{
    return std::make_shared<Bruiser>(
        mediator,
        position,
        calculate_health(800, upgrades),
        30,
        50,
        1,
        1,
        is_player
    );
}

std::shared_ptr<Unit> SoldierFactory::create_unit(
    GameMediator& mediator,
    COORD position,
    bool is_player,
    const PlayerUpgrades& upgrades
) const
{
    return std::make_shared<Soldier>(
        mediator,
        position,
        calculate_health(480, upgrades),
        15,
        60,
        3,
        2,
        is_player
    );
}

std::shared_ptr<Unit> SpyFactory::create_unit(
    GameMediator& mediator,
    COORD position,
    bool is_player,
    const PlayerUpgrades& upgrades
) const
{
    return std::make_shared<Spy>(
        mediator,
        position,
        calculate_health(450, upgrades),
        15,
        0,
        1,
        3,
        is_player
    );
}

std::shared_ptr<Unit> WorkerFactory::create_unit(
    GameMediator& mediator,
    COORD position,
    bool is_player,
    const PlayerUpgrades& upgrades
) const
{
    return std::make_shared<Worker>(
        mediator,
        position,
        calculate_health(350, upgrades),
        10,
        0,
        1,
        1,
        is_player
    );
}

std::shared_ptr<Unit> HealerFactory::create_unit(
    GameMediator& mediator,
    COORD position,
    bool is_player,
    const PlayerUpgrades& upgrades
) const
{
    return std::make_shared<Healer>(
        mediator,
        position,
        calculate_health(250, upgrades),
        5,
        30,
        999,
        1,
        is_player
    );
}

std::shared_ptr<Unit> CannoneerFactory::create_unit(
    GameMediator& mediator,
    COORD position,
    bool is_player,
    const PlayerUpgrades& upgrades
) const
{
    return std::make_shared<Cannoneer>(
        mediator,
        position,
        calculate_health(250, upgrades),
        0,
        40,
        999,
        1,
        is_player
    );
}

std::shared_ptr<Unit> SamuraiFactory::create_unit(
    GameMediator& mediator,
    COORD position,
    bool is_player,
    const PlayerUpgrades& upgrades
) const
{
    return std::make_shared<Samurai>(
        mediator,
        position,
        calculate_health(650, upgrades),
        20,
        60,
        1,
        2,
        is_player
    );
}
