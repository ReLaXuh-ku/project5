#pragma once

#include "BuildingType.h"

struct BuildingConstructionParameters
{
    int wood_cost;
    int stone_cost;
    int duration_ticks;
};

bool get_building_construction_parameters(
    BuildingType type,
    BuildingConstructionParameters& parameters
);
