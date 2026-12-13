#include "CommandHistory.h"

void CommandHistory::add_command(std::unique_ptr<Command> command) {
    if (command) {
        commands.push_back(std::move(command));
    }
}

void CommandHistory::clear() {
    commands.clear();
}

std::size_t CommandHistory::get_size() const {
    return commands.size();
}

bool CommandHistory::is_empty() const {
    return commands.empty();
}
