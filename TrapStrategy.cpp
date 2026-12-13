#include "TrapStrategy.h"

#include "Unit.h"

bool TrapStrategy::apply(
    const InteractionContext& context
) const
{
    if (!context.unit.is_alive())
    {
        return false;
    }

    context.unit.take_damage(100);

    return true;
}
