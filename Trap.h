#pragma once

#include "NeutralObject.h"

class Trap : public NeutralObject
{
public:
    explicit Trap(COORD position);

    bool operator-(const InteractionContext& context);

    char get_symbol() const override;
};
