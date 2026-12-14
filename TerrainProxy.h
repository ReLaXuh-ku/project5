#pragma once

#include <memory>
#include <Windows.h>

#include "Terrain.h"

class Unit;

class TerrainProxy
{
private:
    friend class Game;
    std::unique_ptr<Terrain> terrain;

public:
    TerrainProxy() = default;

    explicit TerrainProxy(std::unique_ptr<Terrain> terrain);

    TerrainProxy(const TerrainProxy&) = delete;
    TerrainProxy& operator=(const TerrainProxy&) = delete;

    TerrainProxy(TerrainProxy&&) noexcept = default;
    TerrainProxy& operator=(TerrainProxy&&) noexcept = default;

    ~TerrainProxy() = default;

    bool can_enter(const Unit& unit) const;

    bool can_leave(const Unit& unit) const;

    int get_defense_bonus(const Unit& unit) const;

    char get_symbol() const;

    bool is_present() const;

    COORD get_position() const;
};
