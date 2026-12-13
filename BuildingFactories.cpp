#include "BuildingFactories.h"

#include "Barracks.h"
#include "Warehouse.h"
#include "Hospital.h"
#include "Laboratory.h"

std::shared_ptr<Building> BarracksFactory::create_building(
    GameMediator& mediator,
    COORD position,
    bool is_player
) const
{
    return std::make_shared<Barracks>(
        mediator,
        position,
        1300,
        10,
        0,
        BuildingState::under_construction,
        200,
        5,
        is_player
    );
}

std::shared_ptr<Building> WarehouseFactory::create_building(
    GameMediator& mediator,
    COORD position,
    bool is_player
) const
{
    return std::make_shared<Warehouse>(
        mediator,
        position,
        1000,
        5,
        0,
        BuildingState::under_construction,
        2000,
        300,
        200,
        5,
        is_player
    );
}

std::shared_ptr<Building> HospitalFactory::create_building(
    GameMediator& mediator,
    COORD position,
    bool is_player
) const
{
    return std::make_shared<Hospital>(
        mediator,
        position,
        1200,
        5,
        0,
        BuildingState::under_construction,
        30,
        30,
        200,
        5,
        is_player
    );
}

std::shared_ptr<Building> LaboratoryFactory::create_building(
    GameMediator& mediator,
    COORD position,
    bool is_player
) const
{
    return std::make_shared<Laboratory>(
        mediator,
        position,
        1000,
        5,
        0,
        BuildingState::under_construction,
        200,
        5,
        is_player
    );
}
