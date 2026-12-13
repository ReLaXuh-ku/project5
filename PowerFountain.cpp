#include "PowerFountain.h"

#include <memory>

#include "PowerFountainStrategy.h"

PowerFountain::PowerFountain(COORD position)
    : NeutralObject(
        position,
        std::make_unique<PowerFountainStrategy>()
    )
{
}

bool PowerFountain::operator*(
    const InteractionContext& context
    )
{
    return interact(context);
}

char PowerFountain::get_symbol() const
{
    return 'F';
}
