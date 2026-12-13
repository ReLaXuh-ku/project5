#include "Laboratory.h"

#include <optional>

#include "GameEvent.h"

Laboratory::Laboratory(
    GameMediator& mediator,
    COORD position,
    int health,
    int armor,
    int level,
    BuildingState state,
    int health_upgrade_bonus,
    int armor_upgrade_bonus,
    bool is_player
)
    : Building(
        mediator,
        position,
        health,
        armor,
        BuildingType::laboratory,
        level,
        state,
        is_player
    ),
    health_upgrade_bonus(
        health_upgrade_bonus > 0 ? health_upgrade_bonus : 0
    ),
    armor_upgrade_bonus(
        armor_upgrade_bonus > 0 ? armor_upgrade_bonus : 0
    ),
    health_upgrade_researched(false),
    cannoneer_researched(false),
    samurai_researched(false),
    current_research(ResearchType::unit_health_upgrade),
    research_in_progress(false),
    research_progress(0),
    research_required(0),
    research_generation(0)
{
}

void Laboratory::apply_upgrade_bonuses()
{
    increase_max_health(health_upgrade_bonus);
    increase_armor(armor_upgrade_bonus);
}

bool Laboratory::can_produce() const
{
    return is_alive() &&
        get_state() == BuildingState::active &&
        get_level() >= 2;
}

bool Laboratory::can_produce_unit(UnitType unit_type) const
{
    if (!can_produce())
    {
        return false;
    }

    switch (unit_type)
    {
    case UnitType::cannoneer:
        return get_level() >= 2 && cannoneer_researched;

    case UnitType::samurai:
        return get_level() >= 3 && samurai_researched;

    default:
        return false;
    }
}

bool Laboratory::can_research(ResearchType research_type) const
{
    if (!is_alive() ||
        get_state() != BuildingState::active ||
        research_in_progress)
    {
        return false;
    }

    switch (research_type)
    {
    case ResearchType::unit_health_upgrade:
        return get_level() >= 1 && !health_upgrade_researched;

    case ResearchType::unlock_cannoneer:
        return get_level() >= 2 && !cannoneer_researched;

    case ResearchType::unlock_samurai:
        return get_level() >= 3 && !samurai_researched;

    default:
        return false;
    }
}

bool Laboratory::start_research(
    ResearchType research_type,
    int required_work
)
{
    if (!can_research(research_type) || required_work <= 0)
    {
        return false;
    }

    current_research = research_type;

    research_in_progress = true;
    ++research_generation;
    research_progress = 0;
    research_required = required_work;

    return true;
}

void Laboratory::advance_research(int work_amount)
{
    if (!is_alive() ||
        get_state() != BuildingState::active ||
        !research_in_progress ||
        research_required <= 0 ||
        work_amount <= 0)
    {
        return;
    }

    const int remaining_work =
        research_required - research_progress;

    if (work_amount >= remaining_work)
    {
        research_progress = research_required;
    }
    else
    {
        research_progress += work_amount;
    }
}

bool Laboratory::complete_research()
{
    if (!is_alive() ||
        get_state() != BuildingState::active ||
        !research_in_progress ||
        research_required <= 0 ||
        research_progress < research_required)
    {
        return false;
    }

    switch (current_research)
    {
    case ResearchType::unit_health_upgrade:
        health_upgrade_researched = true;
        break;

    case ResearchType::unlock_cannoneer:
        cannoneer_researched = true;
        break;

    case ResearchType::unlock_samurai:
        samurai_researched = true;
        break;

    default:
        return false;
    }

    GameEvent event(
        EventType::research_completed,
        is_player_building(),
        current_research,
        get_position(),
        get_object_id() > 0
            ? std::optional<int>(get_object_id())
            : std::nullopt
    );

    mediator.notify(event);

    research_in_progress = false;
    research_progress = 0;
    research_required = 0;

    return true;
}

bool Laboratory::is_researching() const
{
    return research_in_progress;
}

bool Laboratory::is_research_completed(
    ResearchType research_type
) const
{
    switch (research_type)
    {
    case ResearchType::unit_health_upgrade:
        return health_upgrade_researched;

    case ResearchType::unlock_cannoneer:
        return cannoneer_researched;

    case ResearchType::unlock_samurai:
        return samurai_researched;

    default:
        return false;
    }
}

int Laboratory::get_research_progress() const
{
    return research_progress;
}

int Laboratory::get_research_required() const
{
    return research_required;
}

std::uint64_t Laboratory::get_research_generation() const
{
    return research_generation;
}

int Laboratory::get_unit_health_bonus() const
{
    if (!health_upgrade_researched)
    {
        return 0;
    }

    return unit_health_bonus;
}
