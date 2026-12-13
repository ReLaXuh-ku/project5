#pragma once

#include "BuildingFactory.h"

class BarracksFactory : public BuildingFactory
{
public:
    std::shared_ptr<Building> create_building(
        GameMediator& mediator,
        COORD position,
        bool is_player
    ) const override;
};

class WarehouseFactory : public BuildingFactory
{
public:
    std::shared_ptr<Building> create_building(
        GameMediator& mediator,
        COORD position,
        bool is_player
    ) const override;
};

class HospitalFactory : public BuildingFactory
{
public:
    std::shared_ptr<Building> create_building(
        GameMediator& mediator,
        COORD position,
        bool is_player
    ) const override;
};

class LaboratoryFactory : public BuildingFactory
{
public:
    std::shared_ptr<Building> create_building(
        GameMediator& mediator,
        COORD position,
        bool is_player
    ) const override;
};
