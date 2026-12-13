#pragma once

#include <Windows.h>
#include <memory>
#include <optional>

#include "EventType.h"
#include "UnitType.h"
#include "BuildingType.h"
#include "ResearchType.h"
#include "IResourceContainer.h"

struct GameEvent
{
    EventType type;
    bool is_player;

    COORD position;

    std::optional<int> unit_id;
    std::optional<int> building_id;
    std::optional<int> killer_id;

    std::optional<UnitType> unit_type;

    std::optional<UnitType> killer_type;
    std::optional<bool> killer_is_player;

    std::optional<BuildingType> building_type;
    std::optional<int> building_level;

    std::optional<ResearchType> research_type;
    std::optional<char> neutral_object_symbol;

    std::weak_ptr<IResourceContainer> resource_source;

    GameEvent(
        EventType type,
        UnitType unit_type,
        bool is_player,
        COORD position,
        std::optional<int> unit_id,
        std::optional<UnitType> killer_type = std::nullopt,
        std::optional<bool> killer_is_player = std::nullopt,
        std::optional<int> killer_id = std::nullopt
    )
        : type(type),
        is_player(is_player),
        position(position),
        unit_id(unit_id.has_value() && unit_id.value() > 0
            ? unit_id
            : std::nullopt),
        building_id(std::nullopt),
        killer_id(killer_id.has_value() && killer_id.value() > 0
            ? killer_id
            : std::nullopt),
        unit_type(unit_type),
        killer_type(killer_type),
        killer_is_player(killer_is_player),
        building_type(std::nullopt),
        building_level(std::nullopt),
        research_type(std::nullopt),
        neutral_object_symbol(std::nullopt),
        resource_source()
    {
    }

    GameEvent(
        EventType type,
        bool is_player,
        BuildingType building_type,
        int building_level,
        COORD position,
        std::optional<int> building_id
    )
        : type(type),
        is_player(is_player),
        position(position),
        unit_id(std::nullopt),
        building_id(building_id.has_value() && building_id.value() > 0
            ? building_id
            : std::nullopt),
        killer_id(std::nullopt),
        unit_type(std::nullopt),
        killer_type(std::nullopt),
        killer_is_player(std::nullopt),
        building_type(building_type),
        building_level(building_level),
        research_type(std::nullopt),
        neutral_object_symbol(std::nullopt),
        resource_source()
    {
    }

    GameEvent(
        EventType type,
        bool is_player,
        COORD position,
        const std::shared_ptr<IResourceContainer>& resource_source,
        std::optional<int> unit_id
    )
        : type(type),
        is_player(is_player),
        position(position),
        unit_id(unit_id.has_value() && unit_id.value() > 0
            ? unit_id
            : std::nullopt),
        building_id(std::nullopt),
        killer_id(std::nullopt),
        unit_type(UnitType::worker),
        killer_type(std::nullopt),
        killer_is_player(std::nullopt),
        building_type(std::nullopt),
        building_level(std::nullopt),
        research_type(std::nullopt),
        neutral_object_symbol(std::nullopt),
        resource_source(resource_source)
    {
    }

    GameEvent(
        EventType type,
        bool is_player,
        ResearchType research_type,
        COORD position,
        std::optional<int> building_id
    )
        : type(type),
        is_player(is_player),
        position(position),
        unit_id(std::nullopt),
        building_id(building_id.has_value() && building_id.value() > 0
            ? building_id
            : std::nullopt),
        killer_id(std::nullopt),
        unit_type(std::nullopt),
        killer_type(std::nullopt),
        killer_is_player(std::nullopt),
        building_type(std::nullopt),
        building_level(std::nullopt),
        research_type(research_type),
        neutral_object_symbol(std::nullopt),
        resource_source()
    {
    }

    GameEvent(
        EventType type,
        bool is_player,
        COORD position,
        std::optional<int> unit_id,
        char neutral_object_symbol
    )
        : type(type),
        is_player(is_player),
        position(position),
        unit_id(unit_id.has_value() && unit_id.value() > 0
            ? unit_id
            : std::nullopt),
        building_id(std::nullopt),
        killer_id(std::nullopt),
        unit_type(std::nullopt),
        killer_type(std::nullopt),
        killer_is_player(std::nullopt),
        building_type(std::nullopt),
        building_level(std::nullopt),
        research_type(std::nullopt),
        neutral_object_symbol(neutral_object_symbol),
        resource_source()
    {
    }
};
