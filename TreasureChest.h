#pragma once

#include "NeutralObject.h"

class TreasureChest : public NeutralObject
{
public:
    explicit TreasureChest(COORD position);

    bool operator+(const InteractionContext& context);

    char get_symbol() const override;
};
