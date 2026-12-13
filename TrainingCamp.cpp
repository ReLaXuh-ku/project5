#include "TrainingCamp.h"

#include <memory>

#include "TrainingCampStrategy.h"

TrainingCamp::TrainingCamp(COORD position)
    : NeutralObject(
        position,
        std::make_unique<TrainingCampStrategy>()
    )
{
}

bool TrainingCamp::operator/(
    const InteractionContext& context
    )
{
    return interact(context);
}

char TrainingCamp::get_symbol() const
{
    return 'C';
}
