#pragma once

#include <memory>

#include "Unit.h"
#include "PlayerUpgrades.h"

class UnitFactory
{
public:
    virtual ~UnitFactory() = default;

    virtual std::shared_ptr<Unit> create_unit(
        GameMediator& mediator,
        COORD position,
        bool is_player,
        const PlayerUpgrades& upgrades
    ) const = 0;
};
