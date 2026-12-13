#include "NeutralObject.h"

#include <utility>

NeutralObject::NeutralObject(
    COORD position,
    std::unique_ptr<InteractionStrategy> strategy
)
    : strategy(std::move(strategy)),
    active(true),
    position(position)
{
}

bool NeutralObject::interact(const InteractionContext& context)
{
    if (!active || !strategy)
    {
        return false;
    }

    if (!strategy->apply(context))
    {
        return false;
    }

    active = false;

    return true;
}

bool NeutralObject::is_active() const
{
    return active;
}

COORD NeutralObject::get_position() const
{
    return position;
}
