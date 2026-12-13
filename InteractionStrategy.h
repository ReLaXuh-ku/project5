#pragma once

#include "InteractionContext.h"

class InteractionStrategy
{
public:
    virtual ~InteractionStrategy() = default;

    virtual bool apply(const InteractionContext& context) const = 0;
};
