#pragma once

#include "Command.h"

#include <memory>
#include <string>

enum class CommandRequestType
{
    ignored,
    game_command,
    help,
    status,
    log,
    log_format,
    log_sink,
    quit,
    invalid
};

struct CommandRequest
{
    CommandRequestType type = CommandRequestType::invalid;
    std::string input_line;
    std::string argument;
    std::string error_message;
    std::unique_ptr<Command> command;
};
