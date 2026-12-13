#include "Trap.h"

#include <memory>

#include "TrapStrategy.h"

Trap::Trap(COORD position)
    : NeutralObject(
        position,
        std::make_unique<TrapStrategy>()
    )
{
}

bool Trap::operator-(const InteractionContext& context)
{
    return interact(context);
}

char Trap::get_symbol() const
{
    return 'T';
}
