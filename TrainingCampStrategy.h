#pragma once

#include "InteractionStrategy.h"

class TrainingCampStrategy : public InteractionStrategy
{
public:
    bool apply(const InteractionContext& context) const override;
};
