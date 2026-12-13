#include "ResearchCommand.h"

#include "Game.h"

ResearchCommand::ResearchCommand(
    Game& game,
    int laboratory_id,
    ResearchType research_type,
    int required_work
)
    : game(game),
    laboratory_id(laboratory_id),
    research_type(research_type),
    required_work(required_work)
{
}

bool ResearchCommand::execute()
{
    return game.start_research(
        laboratory_id,
        research_type,
        required_work
    );
}
