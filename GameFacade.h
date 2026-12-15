#pragma once

#include <memory>
#include <ostream>
#include <string>
#include <functional>
#include <utility>

#include "CommandChain.h"
#include "CommandHistory.h"
#include "CommandRequest.h"
#include "LoggingProxy.h"

class Game;
class GameEventLog;

using SaveRequestHandler = std::function<void(std::string)>;

class GameFacade
{
private:
    Game& game;
    std::shared_ptr<GameEventLog> event_log;
    CommandChain command_chain;
    CommandHistory command_history;
    std::shared_ptr<LoggingProxy> logging_proxy;

    void print_help(std::ostream& output) const;
    void print_status(std::ostream& output) const;

public:
    GameFacade(Game& game, std::shared_ptr<GameEventLog> event_log);

    // Parser-only: factories bind Game references but do not query game state.
    CommandRequest prepare_command(const std::string& line) const;

    bool execute_command(CommandRequest request, std::ostream& output,
        bool* state_changed = nullptr,
        bool* status_requested = nullptr,
        bool* state_replaced = nullptr,
        const SaveRequestHandler& save_request_handler = {});
    void print_current_status(std::ostream& output) const;

    std::size_t get_history_size() const;
};
