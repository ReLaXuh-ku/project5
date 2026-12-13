#pragma once

#include "Command.h"

class Game;
enum class ResearchType;

class ResearchCommand : public Command {
private:
    Game& game;
    int laboratory_id;
    ResearchType research_type;
    int required_work;

public:
    ResearchCommand(
        Game& game,
        int laboratory_id,
        ResearchType research_type,
        int required_work
    );

    bool execute() override;
};
