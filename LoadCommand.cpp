#include "LoadCommand.h"

#include "Game.h"
#include "GameLoader.h"
#include "LogEvent.h"

#include <exception>
#include <utility>

LoadCommand::LoadCommand(Game& game, std::string filename)
    : game(game), filename(std::move(filename)), error_message()
{
}

bool LoadCommand::execute()
{
    try
    {
        const GameMemento memento = GameLoader{}.load(filename);
        game.restore_memento(memento);
        game.get_log_mediator().notify(LogEvent(
            LogLevel::info, LogSource::load,
            "Game state loaded from '" + filename + "'"));
        return true;
    }
    catch (const std::exception& error)
    {
        error_message = error.what();
    }
    catch (...)
    {
        error_message = "unexpected error while loading save";
    }

    game.get_log_mediator().notify(LogEvent(
        LogLevel::error, LogSource::load,
        "Could not load '" + filename + "': " + error_message));
    return false;
}

const std::string& LoadCommand::get_error_message() const
{
    return error_message;
}
