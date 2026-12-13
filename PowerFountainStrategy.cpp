#include "PowerFountainStrategy.h"

#include "Unit.h"

bool PowerFountainStrategy::apply(
    const InteractionContext& context
) const
{
    if (!context.unit.is_alive())
    {
        return false;
    }

    context.unit.increase_attack(20);

    return true;
}
