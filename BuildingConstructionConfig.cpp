#include "BuildingConstructionConfig.h"

bool get_building_construction_parameters(
    BuildingType type,
    BuildingConstructionParameters& parameters
)
{
    switch (type)
    {
    case BuildingType::barracks:
        parameters = { 150, 200, 7 };
        return true;
    case BuildingType::warehouse:
        parameters = { 100, 100, 4 };
        return true;
    case BuildingType::hospital:
        parameters = { 100, 150, 5 };
        return true;
    case BuildingType::laboratory:
        parameters = { 200, 250, 8 };
        return true;
    case BuildingType::base:
    default:
        return false;
    }
}
