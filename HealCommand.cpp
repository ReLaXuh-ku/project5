#include "HealCommand.h"

#include "Game.h"

HealCommand::HealCommand(Game& game, int hospital_id)
    : game(game),
    hospital_id(hospital_id)
{
}

bool HealCommand::execute()
{
    return game.heal(hospital_id);
}
