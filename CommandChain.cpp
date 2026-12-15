#include "CommandChain.h"

#include <sstream>
#include <limits>
#include <utility>

#include "AttackCommand.h"
#include "BuildBuildingCommand.h"
#include "CancelCollectionCommand.h"
#include "CollectResourceCommand.h"
#include "CreateUnitCommand.h"
#include "Command.h"
#include "DistributeResourcesCommand.h"
#include "Game.h"
#include "HealCommand.h"
#include "MoveUnitCommand.h"
#include "LoadCommand.h"
#include "ResearchCommand.h"
#include "SaveCommand.h"
#include "ResourceType.h"
#include "PowerFountain.h"
#include "TrainingCamp.h"
#include "Trap.h"
#include "TreasureChest.h"
#include "UnitType.h"
#include "BuildingType.h"
#include "ResearchType.h"
#include "UpgradeBuildingCommand.h"

namespace
{
    class FunctionalCommand : public Command
    {
    private:
        std::function<bool()> action;

    public:
        explicit FunctionalCommand(std::function<bool()> action)
            : action(std::move(action))
        {
        }

        bool execute() override
        {
            return action();
        }
    };

    bool parse_integer(const std::string& value, int& result)
    {
        try
        {
            std::size_t parsed_characters = 0;
            const int parsed_value = std::stoi(value, &parsed_characters);
            if (parsed_characters != value.size())
            {
                return false;
            }
            result = parsed_value;
            return true;
        }
        catch (...)
        {
            return false;
        }
    }

    bool parse_unit_type(const std::string& value, UnitType& type)
    {
        if (value == "bruiser") type = UnitType::bruiser;
        else if (value == "soldier") type = UnitType::soldier;
        else if (value == "spy") type = UnitType::spy;
        else if (value == "worker") type = UnitType::worker;
        else if (value == "healer") type = UnitType::healer;
        else if (value == "cannoneer") type = UnitType::cannoneer;
        else if (value == "samurai") type = UnitType::samurai;
        else return false;
        return true;
    }

    bool parse_building_type(const std::string& value, BuildingType& type)
    {
        if (value == "barracks") type = BuildingType::barracks;
        else if (value == "warehouse") type = BuildingType::warehouse;
        else if (value == "hospital") type = BuildingType::hospital;
        else if (value == "laboratory") type = BuildingType::laboratory;
        else return false;
        return true;
    }

    bool parse_resource_type(const std::string& value, ResourceType& type)
    {
        if (value == "wood") type = ResourceType::wood;
        else if (value == "stone") type = ResourceType::stone;
        else return false;
        return true;
    }

    bool parse_research_type(const std::string& value, ResearchType& type)
    {
        if (value == "health") type = ResearchType::unit_health_upgrade;
        else if (value == "cannoneer") type = ResearchType::unlock_cannoneer;
        else if (value == "samurai") type = ResearchType::unlock_samurai;
        else return false;
        return true;
    }

}

CommandHandler::CommandHandler(
    std::string command_name,
    CommandFactory command_factory
)
    : command_name(std::move(command_name)),
    command_factory(std::move(command_factory)),
    next()
{
}

void CommandHandler::append(std::unique_ptr<CommandHandler> handler)
{
    if (next == nullptr)
    {
        next = std::move(handler);
        return;
    }

    next->append(std::move(handler));
}

std::unique_ptr<Command> CommandHandler::handle(
    Game& game,
    const std::vector<std::string>& arguments
) const
{
    if (!arguments.empty() && arguments.front() == command_name)
    {
        return command_factory(game, arguments);
    }

    return next == nullptr ? nullptr : next->handle(game, arguments);
}

CommandChain::CommandChain()
    : first()
{
    auto add_handler = [this](
        const std::string& name,
        CommandHandler::CommandFactory factory)
    {
        auto handler = std::make_unique<CommandHandler>(name, std::move(factory));
        if (first == nullptr)
        {
            first = std::move(handler);
        }
        else
        {
            first->append(std::move(handler));
        }
    };

    add_handler("move", [](Game& game, const auto& args) -> std::unique_ptr<Command> {
        int id = 0, x = 0, y = 0;
        if (args.size() != 4 || !parse_integer(args[1], id) ||
            !parse_integer(args[2], x) || !parse_integer(args[3], y)) return nullptr;
        return std::make_unique<MoveUnitCommand>(game, id, x, y);
    });

    add_handler("load", [](Game& game, const auto& args) -> std::unique_ptr<Command> {
        if (args.size() != 2 || args[1].empty()) return nullptr;
        return std::make_unique<LoadCommand>(game, args[1]);
    });

    add_handler("save", [](Game&, const auto& args) -> std::unique_ptr<Command> {
        if (args.size() != 2 || args[1].empty()) return nullptr;
        return std::make_unique<SaveCommand>(args[1]);
    });

    add_handler("attack", [](Game& game, const auto& args) -> std::unique_ptr<Command> {
        int attacker = 0, target = 0;
        if (args.size() != 3 || !parse_integer(args[1], attacker) ||
            !parse_integer(args[2], target)) return nullptr;
        return std::make_unique<AttackCommand>(game, attacker, target);
    });

    add_handler("train", [](Game& game, const auto& args) -> std::unique_ptr<Command> {
        int producer = 0, x = 0, y = 0;
        UnitType type;
        if (args.size() != 5 || !parse_integer(args[1], producer) ||
            !parse_unit_type(args[2], type) || !parse_integer(args[3], x) ||
            !parse_integer(args[4], y)) return nullptr;
        return std::make_unique<CreateUnitCommand>(game, producer, type, x, y);
    });

    add_handler("build", [](Game& game, const auto& args) -> std::unique_ptr<Command> {
        BuildingType type;
        int worker = 0, x = 0, y = 0;
        if (args.size() != 5 || !parse_building_type(args[1], type) ||
            !parse_integer(args[2], worker) || !parse_integer(args[3], x) ||
            !parse_integer(args[4], y)) return nullptr;
        return std::make_unique<BuildBuildingCommand>(game, type, worker, x, y);
    });

    add_handler("upgrade", [](Game& game, const auto& args) -> std::unique_ptr<Command> {
        int building = 0, worker = 0, wood = 0, stone = 0, work = 0;
        if (args.size() != 6 || !parse_integer(args[1], building) ||
            !parse_integer(args[2], worker) || !parse_integer(args[3], wood) ||
            !parse_integer(args[4], stone) || !parse_integer(args[5], work)) return nullptr;
        return std::make_unique<UpgradeBuildingCommand>(
            game, building, worker, wood, stone, work);
    });

    add_handler("gather", [](Game& game, const auto& args) -> std::unique_ptr<Command> {
        int worker = 0, x = 0, y = 0;
        ResourceType type;
        if (args.size() != 5 || !parse_integer(args[1], worker) ||
            !parse_resource_type(args[2], type) || !parse_integer(args[3], x) ||
            !parse_integer(args[4], y)) return nullptr;
        return std::make_unique<CollectResourceCommand>(game, worker, type, x, y);
    });

    add_handler("cancel", [](Game& game, const auto& args) -> std::unique_ptr<Command> {
        int worker = 0;
        if (args.size() != 2 || !parse_integer(args[1], worker)) return nullptr;
        return std::make_unique<CancelCollectionCommand>(game, worker);
    });

    add_handler("heal", [](Game& game, const auto& args) -> std::unique_ptr<Command> {
        int hospital = 0;
        if (args.size() != 2 || !parse_integer(args[1], hospital)) return nullptr;
        return std::make_unique<HealCommand>(game, hospital);
    });

    add_handler("research", [](Game& game, const auto& args) -> std::unique_ptr<Command> {
        int laboratory = 0, work = 0;
        ResearchType type;
        if (args.size() != 4 || !parse_integer(args[1], laboratory) ||
            !parse_research_type(args[2], type) || !parse_integer(args[3], work)) return nullptr;
        return std::make_unique<ResearchCommand>(game, laboratory, type, work);
    });

    add_handler("collect", [](Game& game, const auto& args) -> std::unique_ptr<Command> {
        int worker = 0, amount = 0;
        ResourceType type;
        if (args.size() != 4 || !parse_integer(args[1], worker) ||
            !parse_resource_type(args[2], type) || !parse_integer(args[3], amount)) return nullptr;
        return std::make_unique<FunctionalCommand>([&game, worker, type, amount]() {
            return game.collect_resource(worker, type, amount) > 0;
        });
    });

    add_handler("distribute", [](Game& game, const auto& args) -> std::unique_ptr<Command> {
        int worker = 0;
        if (args.size() != 2 || !parse_integer(args[1], worker)) return nullptr;
        return std::make_unique<DistributeResourcesCommand>(game, worker);
    });

    add_handler("interact", [](Game& game, const auto& args) -> std::unique_ptr<Command> {
        int unit_id = 0;
        if (args.size() != 2 || !parse_integer(args[1], unit_id)) return nullptr;
        return std::make_unique<FunctionalCommand>([&game, unit_id]() {
            return game.interact_with_neutral_object(unit_id);
        });
    });

    add_handler("neutral", [](Game& game, const auto& args) -> std::unique_ptr<Command> {
        int x = 0, y = 0;
        if (args.size() != 4 || args[1].size() != 1 ||
            !parse_integer(args[2], x) || !parse_integer(args[3], y) ||
            x < 0 || y < 0 ||
            x > (std::numeric_limits<SHORT>::max)() ||
            y > (std::numeric_limits<SHORT>::max)()) return nullptr;
        const char symbol = args[1][0];
        const COORD position{ static_cast<SHORT>(x), static_cast<SHORT>(y) };
        return std::make_unique<FunctionalCommand>([&game, symbol, position]() {
            std::unique_ptr<NeutralObject> object;
            switch (symbol)
            {
            case 'S': object = std::make_unique<TreasureChest>(position); break;
            case 'F': object = std::make_unique<PowerFountain>(position); break;
            case 'C': object = std::make_unique<TrainingCamp>(position); break;
            case 'T': object = std::make_unique<Trap>(position); break;
            default: return false;
            }
            return game.place_neutral_object(position, std::move(object));
        });
    });
}

std::unique_ptr<Command> CommandChain::create_command(
    Game& game,
    const std::vector<std::string>& arguments
) const
{
    return first == nullptr ? nullptr : first->handle(game, arguments);
}
