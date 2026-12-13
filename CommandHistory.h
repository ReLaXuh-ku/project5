#pragma once

#include "Command.h"

#include <memory>
#include <vector>

class CommandHistory {
private:
    std::vector<std::unique_ptr<Command>> commands;

public:
    void add_command(std::unique_ptr<Command> command);

    void clear();

    std::size_t get_size() const;

    bool is_empty() const;
};
