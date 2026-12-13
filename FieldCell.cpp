#include "FieldCell.h"

#include <utility>

#include "Unit.h"
#include "Building.h"
#include "NeutralObject.h"
#include "Terrain.h"

FieldCell::FieldCell(COORD position)
    : position(position),
    terrain(),
    neutral_object(nullptr),
    unit(nullptr),
    building(nullptr)
{
}

FieldCell::~FieldCell() = default;

FieldCell::FieldCell(FieldCell&& other) noexcept = default;

FieldCell& FieldCell::operator=(FieldCell&& other) noexcept = default;

COORD FieldCell::get_position() const
{
    return position;
}

bool FieldCell::has_unit() const
{
    return unit != nullptr;
}

bool FieldCell::has_building() const
{
    return building != nullptr;
}

bool FieldCell::has_neutral_object() const
{
    return neutral_object != nullptr &&
        neutral_object->is_active();
}

bool FieldCell::is_occupied() const
{
    return has_unit() || has_building();
}

bool FieldCell::can_place_unit() const
{
    return !has_unit() && !has_building();
}

bool FieldCell::can_place_building() const
{
    return !has_unit() && !has_building();
}

const std::shared_ptr<Unit>& FieldCell::get_unit() const
{
    return unit;
}

const std::shared_ptr<Building>& FieldCell::get_building() const
{
    return building;
}

const std::unique_ptr<NeutralObject>&
FieldCell::get_neutral_object() const
{
    return neutral_object;
}

const TerrainProxy& FieldCell::get_terrain() const
{
    return terrain;
}

bool FieldCell::set_unit(std::shared_ptr<Unit> new_unit)
{
    if (new_unit == nullptr ||
        !new_unit->is_alive() ||
        new_unit->get_position().X != position.X ||
        new_unit->get_position().Y != position.Y ||
        !can_place_unit())
    {
        return false;
    }

    unit = std::move(new_unit);

    unit->set_terrain_armor_bonus(
        terrain.get_defense_bonus(*unit)
    );

    return true;
}

std::shared_ptr<Unit> FieldCell::remove_unit()
{
    if (unit == nullptr)
    {
        return nullptr;
    }

    unit->remove_terrain_armor_bonus();

    return std::move(unit);
}

bool FieldCell::set_building(
    std::shared_ptr<Building> new_building
)
{
    if (new_building == nullptr ||
        !new_building->is_alive() ||
        new_building->get_position().X != position.X ||
        new_building->get_position().Y != position.Y ||
        !can_place_building())
    {
        return false;
    }

    building = std::move(new_building);

    return true;
}

std::shared_ptr<Building> FieldCell::remove_building()
{
    return std::move(building);
}


bool FieldCell::set_neutral_object(
    std::unique_ptr<NeutralObject> new_object
)
{
    if (new_object == nullptr ||
        !new_object->is_active() ||
        new_object->get_position().X != position.X ||
        new_object->get_position().Y != position.Y ||
        (neutral_object != nullptr && neutral_object->is_active()))
    {
        return false;
    }

    neutral_object = std::move(new_object);

    return true;
}

std::unique_ptr<NeutralObject>
FieldCell::remove_neutral_object()
{
    return std::move(neutral_object);
}

void FieldCell::set_terrain(
    std::unique_ptr<Terrain> new_terrain
)
{
    if (unit != nullptr)
    {
        unit->remove_terrain_armor_bonus();
    }

    terrain = TerrainProxy(std::move(new_terrain));

    if (unit != nullptr)
    {
        unit->set_terrain_armor_bonus(
            terrain.get_defense_bonus(*unit)
        );
    }
}
