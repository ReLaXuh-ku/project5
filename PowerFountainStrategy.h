#pragma once

#include "InteractionStrategy.h"

class PowerFountainStrategy : public InteractionStrategy
{
public:
    bool apply(const InteractionContext& context) const override;
};
