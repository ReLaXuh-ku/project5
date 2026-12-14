#pragma once

#include "Building.h"
#include "Unit.h"
#include "ResearchType.h"
#include <cstdint>

class Laboratory : public Building
{
private:
    friend class Game;
    static constexpr int unit_health_bonus = 20;

    int health_upgrade_bonus;
    int armor_upgrade_bonus;

    bool health_upgrade_researched;
    bool cannoneer_researched;
    bool samurai_researched;

    ResearchType current_research;
    bool research_in_progress;

    int research_progress;
    int research_required;
    std::uint64_t research_generation;

protected:
    void apply_upgrade_bonuses() override;

public:
    Laboratory(
        GameMediator& mediator,
        COORD position,
        int health,
        int armor,
        int level,
        BuildingState state,
        int health_upgrade_bonus,
        int armor_upgrade_bonus,
        bool is_player
    );

    bool can_produce() const override;
    bool can_produce_unit(UnitType unit_type) const;

    bool can_research(ResearchType research_type) const;

    bool start_research(
        ResearchType research_type,
        int required_work
    );

    void advance_research(int work_amount);
    bool complete_research();

    bool is_researching() const;
    bool is_research_completed(ResearchType research_type) const;

    int get_research_progress() const;
    int get_research_required() const;
    std::uint64_t get_research_generation() const;

    int get_unit_health_bonus() const;
};
