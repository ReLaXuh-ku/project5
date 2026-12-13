#include "GameEventLog.h"

#include <ostream>
#include <sstream>
#include <utility>

#include "BuildingType.h"
#include "EventType.h"
#include "GameEvent.h"
#include "ResearchType.h"
#include "UnitType.h"

std::mutex GameEventLog::output_mutex;

namespace
{
    const char* unit_name(UnitType type)
    {
        switch (type)
        {
        case UnitType::bruiser: return "Bruiser";
        case UnitType::samurai: return "Samurai";
        case UnitType::soldier: return "Soldier";
        case UnitType::healer: return "Healer";
        case UnitType::cannoneer: return "Cannoneer";
        case UnitType::worker: return "Worker";
        case UnitType::spy: return "Spy";
        default: return "Unit";
        }
    }

    const char* building_name(BuildingType type)
    {
        switch (type)
        {
        case BuildingType::base: return "Base";
        case BuildingType::barracks: return "Barracks";
        case BuildingType::warehouse: return "Warehouse";
        case BuildingType::laboratory: return "Laboratory";
        case BuildingType::hospital: return "Hospital";
        default: return "Building";
        }
    }

    const char* research_name(ResearchType type)
    {
        switch (type)
        {
        case ResearchType::unit_health_upgrade: return "unit health";
        case ResearchType::unlock_cannoneer: return "Cannoneer unlock";
        case ResearchType::unlock_samurai: return "Samurai unlock";
        default: return "research";
        }
    }
}

std::string GameEventLog::format_event(const GameEvent& event)
{
    std::ostringstream line;
    line << (event.is_player ? "Player" : "Enemy") << " ";

    switch (event.type)
    {
    case EventType::unit_created:
        line << "created ";
        if (event.unit_type.has_value())
        {
            line << unit_name(event.unit_type.value());
        }
        if (event.unit_id.has_value())
        {
            line << " #" << event.unit_id.value();
        }
        line << " at (" << event.position.X << ", " << event.position.Y << ")";
        break;

    case EventType::unit_died:
        line << "lost ";
        if (event.unit_type.has_value())
        {
            line << unit_name(event.unit_type.value());
        }
        if (event.unit_id.has_value())
        {
            line << " #" << event.unit_id.value();
        }
        line << " at (" << event.position.X << ", " << event.position.Y << ")";
        break;

    case EventType::unit_killed:
        line.str(std::string());
        line.clear();
        line << (event.killer_is_player.value_or(false) ? "Player" : "Enemy")
            << " unit #" << event.killer_id.value_or(0)
            << " defeated "
            << (event.is_player ? "player" : "enemy")
            << " unit #" << event.unit_id.value_or(0);
        break;

    case EventType::building_construction_started:
        line << "started construction of ";
        if (event.building_type.has_value())
        {
            line << building_name(event.building_type.value());
        }
        if (event.building_id.has_value())
        {
            line << " #" << event.building_id.value();
        }
        line << " at (" << event.position.X << ", " << event.position.Y << ")";
        break;

    case EventType::building_completed:
        line << "completed ";
        if (event.building_type.has_value())
        {
            line << building_name(event.building_type.value());
        }
        if (event.building_id.has_value())
        {
            line << " #" << event.building_id.value();
        }
        break;

    case EventType::building_upgraded:
        line << "upgraded ";
        if (event.building_type.has_value())
        {
            line << building_name(event.building_type.value());
        }
        if (event.building_id.has_value())
        {
            line << " #" << event.building_id.value();
        }
        if (event.building_level.has_value())
        {
            line << " to level " << event.building_level.value();
        }
        break;

    case EventType::building_destroyed:
        line << "lost ";
        if (event.building_type.has_value())
        {
            line << building_name(event.building_type.value());
        }
        if (event.building_id.has_value())
        {
            line << " #" << event.building_id.value();
        }
        break;

    case EventType::research_completed:
        line << "completed research: ";
        if (event.research_type.has_value())
        {
            line << research_name(event.research_type.value());
        }
        break;

    case EventType::gathering_completed:
        line << "worker #" << event.unit_id.value_or(0)
            << " completed gathering";
        break;

    case EventType::gathering_cancelled:
        line << "worker #" << event.unit_id.value_or(0)
            << " cancelled gathering; carried resources were delivered";
        break;

    case EventType::neutral_object_interacted:
        line << "unit #" << event.unit_id.value_or(0)
            << " used neutral object '"
            << event.neutral_object_symbol.value_or('?') << "'";
        break;
    }

    return line.str();
}

void GameEventLog::on_game_event(const GameEvent& event)
{
    std::string entry = format_event(event);
    std::lock_guard<std::mutex> lock(entries_mutex);
    entries.push_back(std::move(entry));
}

std::vector<std::string> GameEventLog::get_entries() const
{
    std::lock_guard<std::mutex> lock(entries_mutex);
    return entries;
}

void GameEventLog::clear()
{
    std::lock_guard<std::mutex> lock(entries_mutex);
    entries.clear();
}

void GameEventLog::print(std::ostream& output) const
{
    const std::vector<std::string> snapshot = get_entries();
    std::lock_guard<std::mutex> output_lock(output_mutex);

    for (const std::string& entry : snapshot)
    {
        output << entry << '\n';
    }
}
