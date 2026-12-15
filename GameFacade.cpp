#include "GameFacade.h"

#include <algorithm>
#include <cctype>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

#include "Base.h"
#include "Building.h"
#include "Field.h"
#include "FieldCell.h"
#include "Game.h"
#include "GameEventLog.h"
#include "Laboratory.h"
#include "NeutralObject.h"
#include "Unit.h"
#include "Worker.h"
#include "LogEvent.h"
#include "Loggers.h"
#include "LogFormatters.h"
#include "LoadCommand.h"
#include "SaveCommand.h"

namespace
{
    const char* unit_type_name(UnitType type)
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
        default: return "Unknown";
        }
    }

    const char* building_type_name(BuildingType type)
    {
        switch (type)
        {
        case BuildingType::base: return "Base";
        case BuildingType::barracks: return "Barracks";
        case BuildingType::warehouse: return "Warehouse";
        case BuildingType::laboratory: return "Laboratory";
        case BuildingType::hospital: return "Hospital";
        default: return "Unknown";
        }
    }

    const char* building_state_name(BuildingState state)
    {
        switch (state)
        {
        case BuildingState::under_construction: return "under construction";
        case BuildingState::active: return "active";
        case BuildingState::upgrading: return "upgrading";
        case BuildingState::destroyed: return "destroyed";
        default: return "unknown";
        }
    }

    const char* worker_task_name(WorkerTaskType task)
    {
        switch (task)
        {
        case WorkerTaskType::gathering_wood: return "gathering wood";
        case WorkerTaskType::gathering_stone: return "gathering stone";
        case WorkerTaskType::building: return "building";
        case WorkerTaskType::upgrading: return "upgrading";
        case WorkerTaskType::none: return "idle";
        default: return "unknown";
        }
    }

    std::vector<std::string> tokenize(const std::string& line)
    {
        std::vector<std::string> tokens;
        std::string token;
        bool quoted = false;
        bool token_started = false;
        for (char character : line)
        {
            if (character == '"')
            {
                quoted = !quoted;
                token_started = true;
            }
            else if (!quoted && std::isspace(static_cast<unsigned char>(character)))
            {
                if (token_started)
                {
                    tokens.push_back(std::move(token));
                    token.clear();
                    token_started = false;
                }
            }
            else
            {
                token += character;
                token_started = true;
            }
        }
        if (quoted) throw std::invalid_argument("Unterminated quoted argument");
        if (token_started) tokens.push_back(std::move(token));
        return tokens;
    }
}

GameFacade::GameFacade(
    Game& game,
    std::shared_ptr<GameEventLog> event_log
)
    : game(game),
    event_log(std::move(event_log)),
    command_chain(),
    command_history(),
    logging_proxy(std::make_shared<LoggingProxy>(
        game.get_log_mediator(), std::make_unique<ConsoleLogger>(std::clog)))
{
    logging_proxy->attach(logging_proxy);
}

void GameFacade::print_help(std::ostream& output) const
{
    output << "Commands:\n"
        << "  help | status | log | quit\n"
        << "  load <filename>\n"
        << "  save <filename>\n"
        << "  log-format <text|json|csv> | log-sink <console|file|null>\n"
        << "  move <unit_id> <x> <y>\n"
        << "  attack <attacker_id> <target_id>\n"
        << "  train <producer_id> <unit_type> <x> <y>\n"
        << "  build <building_type> <worker_id> <x> <y>\n"
        << "  upgrade <building_id> <worker_id> <wood> <stone> <work>\n"
        << "  gather <worker_id> <wood|stone> <x> <y>\n"
        << "  collect <worker_id> <wood|stone> <amount>\n"
        << "  cancel <worker_id> | distribute <worker_id>\n"
        << "  research <laboratory_id> <health|cannoneer|samurai> <work>\n"
        << "  heal <hospital_id> | interact <unit_id>\n"
        << "  neutral <symbol> <x> <y>\n"
        << "Building costs and durations are configured per building type.\n";
}

void GameFacade::print_status(std::ostream& output) const
{
    const Field& field = game.get_field();
    const std::vector<int> unit_ids = game.get_unit_ids();
    const std::vector<int> building_ids = game.get_building_ids();
    std::size_t largest_id_digits = 1;

    for (int object_id : unit_ids)
    {
        largest_id_digits = (std::max)(
            largest_id_digits,
            std::to_string(object_id).size()
        );
    }

    for (int object_id : building_ids)
    {
        largest_id_digits = (std::max)(
            largest_id_digits,
            std::to_string(object_id).size()
        );
    }

    const int cell_width = static_cast<int>(
        (std::max)(std::size_t(2), largest_id_digits)
    );

    output << "Field " << field.get_width() << 'x' << field.get_height()
        << " (cell numbers are unique object IDs)\n";
    output << " y |";
    for (int x = 0; x < field.get_width(); ++x)
    {
        output << std::setw(cell_width) << x << '|';
    }
    output << '\n';

    const auto print_border = [&]()
    {
        output << "   +";
        for (int x = 0; x < field.get_width(); ++x)
        {
            output << std::string(
                static_cast<std::size_t>(cell_width),
                '-'
            ) << '+';
        }
        output << '\n';
    };

    print_border();

    for (int y = 0; y < field.get_height(); ++y)
    {
        output << std::setw(2) << y << '|';
        for (int x = 0; x < field.get_width(); ++x)
        {
            const FieldCell* cell = field.get_cell(
                COORD{ static_cast<SHORT>(x), static_cast<SHORT>(y) }
            );

            std::string cell_text = "*";
            if (cell != nullptr)
            {
                if (cell->get_unit() != nullptr)
                {
                    cell_text = std::to_string(
                        cell->get_unit()->get_object_id()
                    );
                }
                else if (cell->get_building() != nullptr)
                {
                    cell_text = std::to_string(
                        cell->get_building()->get_object_id()
                    );
                }
                else if (cell->get_neutral_object() != nullptr &&
                    cell->get_neutral_object()->is_active())
                {
                    cell_text = "N";
                    cell_text += cell->get_neutral_object()->get_symbol();
                }
                else
                {
                    cell_text = cell->get_terrain().get_symbol();
                }
            }
            output << std::setw(cell_width) << cell_text << '|';
        }
        output << '\n';
        print_border();
    }

    output << "Units:\n";
    for (int object_id : unit_ids)
    {
        std::shared_ptr<Unit> unit = game.get_unit(object_id);
        if (unit != nullptr)
        {
            output << "  #" << object_id << ' '
                << unit_type_name(unit->get_type()) << " hp="
                << unit->get_health_value() << '/'
                << unit->get_max_health_value() << " at ("
                << unit->get_position().X << ',' << unit->get_position().Y
                << ") side=" << (unit->is_player_unit() ? "player" : "enemy");

            COORD movement_target{};
            if (game.get_movement_target(object_id, movement_target))
            {
                output << " moving-to=(" << movement_target.X << ','
                    << movement_target.Y << ')';
            }

            std::shared_ptr<Worker> worker =
                std::dynamic_pointer_cast<Worker>(unit);
            if (worker != nullptr)
            {
                output << " task="
                    << worker_task_name(worker->get_current_task());
                if (worker->get_current_task() == WorkerTaskType::gathering_wood ||
                    worker->get_current_task() == WorkerTaskType::gathering_stone)
                {
                    output << " gathered=" << worker->get_task_progress();
                }
                else if (worker->is_busy() &&
                    worker->get_current_task() != WorkerTaskType::building)
                {
                    output << ' ' << worker->get_task_progress() << '/'
                        << worker->get_required_progress();
                }
            }
            output << '\n';
        }
    }

    output << "Buildings:\n";
    for (int object_id : building_ids)
    {
        std::shared_ptr<Building> building = game.get_building(object_id);
        if (building != nullptr)
        {
            output << "  #" << object_id << ' '
                << building_type_name(building->get_type())
                << " level=" << building->get_level()
                << " state=" << building_state_name(building->get_state())
                << " hp=" << building->get_health_value() << '/'
                << building->get_max_health_value()
                << " at (" << building->get_position().X << ','
                << building->get_position().Y << ')'
                << " side=" << (building->is_player_building() ? "player" : "enemy");

            if (building->get_state() == BuildingState::under_construction &&
                building->get_construction_required() > 0)
            {
                output << " construction="
                    << building->get_construction_progress() << '/'
                    << building->get_construction_required();
            }

            std::shared_ptr<Laboratory> laboratory =
                std::dynamic_pointer_cast<Laboratory>(building);
            if (laboratory != nullptr && laboratory->is_researching())
            {
                output << " research=" << laboratory->get_research_progress()
                    << '/' << laboratory->get_research_required();
            }
            output << '\n';
        }
    }

    for (bool is_player : { false, true })
    {
        std::shared_ptr<Base> base = game.get_base(is_player);
        if (base != nullptr)
        {
            output << (is_player ? "Player" : "Enemy")
                << " resources: wood="
                << base->get_resource_amount(ResourceType::wood)
                << " stone="
                << base->get_resource_amount(ResourceType::stone)
                << " units=" << base->get_current_units() << '/'
                << base->get_max_units() << " buildings="
                << base->get_current_buildings() << '/'
                << base->get_max_buildings() << '\n';
        }
    }

    output << "Successful commands in history: "
        << command_history.get_size() << '\n';
}

void GameFacade::print_current_status(std::ostream& output) const
{
    print_status(output);
}

CommandRequest GameFacade::prepare_command(const std::string& line) const
{
    CommandRequest request;
    request.input_line = line;
    std::vector<std::string> arguments;
    try
    {
        arguments = tokenize(line);
    }
    catch (const std::exception& error)
    {
        request.error_message = std::string("Could not parse command: ") + error.what();
        return request;
    }
    if (arguments.empty())
    {
        request.type = CommandRequestType::ignored;
        return request;
    }

    if (arguments[0] == "help")
    {
        request.type = CommandRequestType::help;
        return request;
    }
    if (arguments[0] == "status")
    {
        request.type = CommandRequestType::status;
        return request;
    }
    if (arguments[0] == "log")
    {
        request.type = CommandRequestType::log;
        return request;
    }
    if ((arguments[0] == "quit" || arguments[0] == "exit") &&
        arguments.size() == 1)
    {
        request.type = CommandRequestType::quit;
        return request;
    }
    if (arguments[0] == "log-format")
    {
        if (arguments.size() == 2)
        {
            request.type = CommandRequestType::log_format;
            request.argument = arguments[1];
        }
        else
        {
            request.error_message = "Usage: log-format <text|json|csv>";
        }
        return request;
    }
    if (arguments[0] == "log-sink")
    {
        if (arguments.size() == 2 &&
            (arguments[1] == "console" || arguments[1] == "null" ||
                arguments[1] == "file"))
        {
            request.type = CommandRequestType::log_sink;
            request.argument = arguments[1];
        }
        else
        {
            request.error_message = "Usage: log-sink <console|file|null>";
        }
        return request;
    }

    request.command = command_chain.create_command(game, arguments);
    if (request.command == nullptr)
    {
        if (arguments[0] == "build")
        {
            request.error_message = "Usage: build <barracks|warehouse|hospital|laboratory> <worker_id> <x> <y>";
        }
        else if (arguments[0] == "gather")
        {
            request.error_message = "Usage: gather <worker_id> <wood|stone> <x> <y>";
        }
        else if (arguments[0] == "load")
        {
            request.error_message = "Usage: load <filename>";
        }
        else if (arguments[0] == "save")
        {
            request.error_message = "Usage: save <filename>";
        }
        else
        {
            request.error_message = "Unknown command or invalid arguments. Type 'help'.";
        }
        return request;
    }
    request.type = CommandRequestType::game_command;
    return request;
}

bool GameFacade::execute_command(
    CommandRequest request,
    std::ostream& output,
    bool* state_changed,
    bool* status_requested,
    bool* state_replaced,
    const SaveRequestHandler& save_request_handler)
{
    if (request.type == CommandRequestType::quit)
    {
        return false;
    }

    if (request.type != CommandRequestType::help)
    {
        game.get_log_mediator().notify(LogEvent(
            LogLevel::info, LogSource::user,
            "Command received: " + request.input_line));
    }

    switch (request.type)
    {
    case CommandRequestType::ignored:
        return true;
    case CommandRequestType::help:
        print_help(output);
        return true;
    case CommandRequestType::status:
        if (status_requested != nullptr)
        {
            *status_requested = true;
        }
        else
        {
            print_status(output);
        }
        return true;
    case CommandRequestType::log:
        if (event_log != nullptr)
        {
            event_log->print(output);
        }
        return true;
    case CommandRequestType::log_format:
        try
        {
            logging_proxy->set_formatter(FormatterFactory::create(request.argument));
            game.get_log_mediator().notify(LogEvent(LogLevel::info, LogSource::user,
                "Logging formatter changed to " + request.argument));
            output << "Logging format changed.\n";
        }
        catch (const std::exception& error)
        {
            output << error.what() << '\n';
            game.get_log_mediator().notify(LogEvent(LogLevel::error, LogSource::user,
                "Could not change logging formatter: " + std::string(error.what())));
        }
        return true;
    case CommandRequestType::log_sink:
    {
        try
        {
            const std::string& sink = request.argument;
            if (sink == "console")
            {
                logging_proxy->set_logger(std::make_unique<ConsoleLogger>(std::clog));
            }
            else if (sink == "null")
            {
                logging_proxy->set_logger(std::make_unique<NullLogger>());
            }
            else if (sink == "file")
            {
                logging_proxy->set_logger(std::make_unique<FileLogger>(
                    "game.txt"));
            }
            else
            {
                throw std::invalid_argument("Usage: log-sink <console|file|null>");
            }
            game.get_log_mediator().notify(LogEvent(LogLevel::info, LogSource::user,
                "Logging sink changed to " + sink));
            output << "Logging sink changed.\n";
        }
        catch (const std::exception& error)
        {
            output << error.what() << '\n';
            game.get_log_mediator().notify(LogEvent(LogLevel::error, LogSource::user,
                "Could not change logging sink: " + std::string(error.what())));
        }
        return true;
    }
    case CommandRequestType::invalid:
        output << (request.error_message.empty()
            ? "Unknown command or invalid arguments. Type 'help'."
            : request.error_message) << '\n';
        return true;
    case CommandRequestType::game_command:
        break;
    case CommandRequestType::quit:
        return false;
    }

    const std::vector<int> previous_units = game.get_unit_ids();
    const std::vector<int> previous_buildings = game.get_building_ids();
    std::unique_ptr<Command> command = std::move(request.command);
    if (!command)
    {
        output << "Action rejected by game rules.\n";
        return true;
    }
    if (const auto save_command = dynamic_cast<const SaveCommand*>(command.get()))
    {
        if (!save_request_handler)
        {
            output << "Save failed: GameThread snapshot service is unavailable.\n";
            return true;
        }
        try
        {
            save_request_handler(save_command->get_filename());
            output << "Save requested for '" << save_command->get_filename() << "'.\n";
        }
        catch (const std::exception& error)
        {
            output << "Save failed: " << error.what() << '\n';
            game.get_log_mediator().notify(LogEvent(LogLevel::error, LogSource::save,
                "Could not queue save '" + save_command->get_filename() + "': " + error.what()));
        }
        return true;
    }
    if (!command->execute())
    {
        if (const auto load_command = dynamic_cast<const LoadCommand*>(command.get()))
            output << "Load failed: " << load_command->get_error_message() << '\n';
        else
            output << "Action rejected by game rules.\n";
        return true;
    }
    const bool replaced = command->replaces_game_state();
    if (replaced)
    {
        command_history.clear();
        if (state_replaced != nullptr) *state_replaced = true;
    }
    if (state_changed != nullptr)
    {
        *state_changed = true;
    }

    game.get_log_mediator().notify(LogEvent(
        command->get_log_level(), LogSource::user,
        "Command executed: " + request.input_line));

    const std::vector<int> current_units = game.get_unit_ids();
    const std::vector<int> current_buildings = game.get_building_ids();
    std::vector<int> created_ids;

    if (!replaced)
    {
        std::set_difference(
            current_units.begin(), current_units.end(),
            previous_units.begin(), previous_units.end(),
            std::back_inserter(created_ids)
        );
        std::set_difference(
            current_buildings.begin(), current_buildings.end(),
            previous_buildings.begin(), previous_buildings.end(),
            std::back_inserter(created_ids)
        );
    }

    if (command->should_record_history())
        command_history.add_command(std::move(command));
    output << "Action completed.";
    if (!created_ids.empty())
    {
        output << " New object ID(s):";
        for (int object_id : created_ids)
        {
            output << ' ' << object_id;
        }
    }
    output << '\n';
    return true;
}

std::size_t GameFacade::get_history_size() const
{
    return command_history.get_size();
}
