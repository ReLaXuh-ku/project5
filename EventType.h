#pragma once

enum class EventType
{
    unit_created,
    unit_died,
    unit_killed,

    gathering_completed,
    gathering_cancelled,

    building_completed,
    building_upgraded,
    building_destroyed,
    building_construction_started,

    research_completed,
    neutral_object_interacted
};
