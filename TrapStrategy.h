#pragma once

#include "InteractionStrategy.h"

class TrapStrategy : public InteractionStrategy
{
public:
    bool apply(const InteractionContext& context) const override;
};
