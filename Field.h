#pragma once

#include <memory>
#include <vector>
#include <Windows.h>

#include "FieldCell.h"

class Unit;
class Building;
class NeutralObject;

class Field
{
private:
    friend class Game;
    int width;
    int height;

    std::vector<std::vector<FieldCell>> grid;

    bool is_inside(COORD position) const;

    bool contains_unit(const Unit* unit) const;
    bool contains_building(const Building* building) const;

public:
    static constexpr int default_width = 20;
    static constexpr int default_height = 20;

    Field();
    Field(int width, int height);

    Field(const Field&) = delete;
    Field& operator=(const Field&) = delete;

    Field(Field&&) noexcept = default;
    Field& operator=(Field&&) noexcept = default;

    int get_width() const;
    int get_height() const;

    bool is_valid_position(COORD position) const;

    FieldCell* get_cell(COORD position);
    const FieldCell* get_cell(COORD position) const;

    bool place_unit(
        COORD position,
        std::shared_ptr<Unit> unit
    );

    bool place_building(
        COORD position,
        std::shared_ptr<Building> building
    );

    bool place_neutral_object(
        COORD position,
        std::unique_ptr<NeutralObject> object
    );

    bool find_route(
        COORD start_position,
        COORD target_position,
        const Unit& unit,
        std::vector<COORD>& route,
        COORD& reachable_target
    ) const;

    bool can_move_unit_to(
        COORD start_position,
        COORD next_position,
        const Unit& unit
    ) const;

    bool move_unit_one_step(
        COORD start_position,
        COORD next_position
    );
};
