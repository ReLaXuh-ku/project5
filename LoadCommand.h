#pragma once

#include "Command.h"

#include <string>

class Game;

class LoadCommand : public Command
{
private:
    Game& game;
    std::string filename;
    std::string error_message;

public:
    LoadCommand(Game& game, std::string filename);

    bool execute() override;
    bool replaces_game_state() const override { return true; }
    bool should_record_history() const override { return false; }
    const std::string& get_error_message() const;
};
