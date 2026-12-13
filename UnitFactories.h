#pragma once

#include "UnitFactory.h"

class BruiserFactory : public UnitFactory
{
public:
    std::shared_ptr<Unit> create_unit(
        GameMediator& mediator,
        COORD position,
        bool is_player,
        const PlayerUpgrades& upgrades
    ) const override;
};

class SoldierFactory : public UnitFactory
{
public:
    std::shared_ptr<Unit> create_unit(
        GameMediator& mediator,
        COORD position,
        bool is_player,
        const PlayerUpgrades& upgrades
    ) const override;
};

class SpyFactory : public UnitFactory
{
public:
    std::shared_ptr<Unit> create_unit(
        GameMediator& mediator,
        COORD position,
        bool is_player,
        const PlayerUpgrades& upgrades
    ) const override;
};

class WorkerFactory : public UnitFactory
{
public:
    std::shared_ptr<Unit> create_unit(
        GameMediator& mediator,
        COORD position,
        bool is_player,
        const PlayerUpgrades& upgrades
    ) const override;
};

class HealerFactory : public UnitFactory
{
public:
    std::shared_ptr<Unit> create_unit(
        GameMediator& mediator,
        COORD position,
        bool is_player,
        const PlayerUpgrades& upgrades
    ) const override;
};

class CannoneerFactory : public UnitFactory
{
public:
    std::shared_ptr<Unit> create_unit(
        GameMediator& mediator,
        COORD position,
        bool is_player,
        const PlayerUpgrades& upgrades
    ) const override;
};

class SamuraiFactory : public UnitFactory
{
public:
    std::shared_ptr<Unit> create_unit(
        GameMediator& mediator,
        COORD position,
        bool is_player,
        const PlayerUpgrades& upgrades
    ) const override;
};
