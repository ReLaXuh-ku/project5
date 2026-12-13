#pragma once

#include "InteractionStrategy.h"

class TreasureChestStrategy : public InteractionStrategy
{
public:
    bool apply(const InteractionContext& context) const override;
};
