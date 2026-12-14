#pragma once

#include <memory>
#include <Windows.h>

#include "TerrainProxy.h"

class Unit;
class Building;
class NeutralObject;
class Terrain;

class FieldCell
{
private:
    friend class Game;
    COORD position;

    TerrainProxy terrain;

    std::unique_ptr<NeutralObject> neutral_object;
    std::shared_ptr<Unit> unit;
    std::shared_ptr<Building> building;

public:
    explicit FieldCell(COORD position);

    ~FieldCell();

    FieldCell(const FieldCell&) = delete;
    FieldCell& operator=(const FieldCell&) = delete;

    FieldCell(FieldCell&& other) noexcept;
    FieldCell& operator=(FieldCell&& other) noexcept;

    COORD get_position() const;

    bool has_unit() const;
    bool has_building() const;
    bool has_neutral_object() const;

    bool is_occupied() const;
    bool can_place_unit() const;
    bool can_place_building() const;

    const std::shared_ptr<Unit>& get_unit() const;
    const std::shared_ptr<Building>& get_building() const;
    const std::unique_ptr<NeutralObject>& get_neutral_object() const;

    const TerrainProxy& get_terrain() const;

    bool set_unit(std::shared_ptr<Unit> new_unit);
    std::shared_ptr<Unit> remove_unit();

    bool set_building(std::shared_ptr<Building> new_building);
    std::shared_ptr<Building> remove_building();

    bool set_neutral_object(
        std::unique_ptr<NeutralObject> new_object
    );

    std::unique_ptr<NeutralObject> remove_neutral_object();

    void set_terrain(std::unique_ptr<Terrain> new_terrain);
};
