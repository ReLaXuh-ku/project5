#include "AttackCommand.h"

#include "Game.h"

AttackCommand::AttackCommand(
    Game& game,
    int attacker_id,
    int target_id
)
    : game(game),
    attacker_id(attacker_id),
    target_id(target_id)
{
}

bool AttackCommand::execute()
{
    return game.attack(attacker_id, target_id);
}
