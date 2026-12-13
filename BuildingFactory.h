#pragma once

#include <memory>

#include "Building.h"

class BuildingFactory
{
public:
    virtual ~BuildingFactory() = default;

    virtual std::shared_ptr<Building> create_building(
        GameMediator& mediator,
        COORD position,
        bool is_player
    ) const = 0;
};
