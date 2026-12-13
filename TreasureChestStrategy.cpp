#include "TreasureChestStrategy.h"

#include "Base.h"
#include "Unit.h"

bool TreasureChestStrategy::apply(
    const InteractionContext& context
) const
{
    if (!context.unit.is_alive() || !context.base.is_alive())
    {
        return false;
    }

    context.base.increase_max_health_and_restore(200);

    return true;
}
