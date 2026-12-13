#include "TrainingCampStrategy.h"

#include "Unit.h"

bool TrainingCampStrategy::apply(
    const InteractionContext& context
) const
{
    if (!context.unit.is_alive())
    {
        return false;
    }

    context.unit.increase_range(1);

    return true;
}
