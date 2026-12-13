#pragma once

#include "NeutralObject.h"

class PowerFountain : public NeutralObject
{
public:
    explicit PowerFountain(COORD position);

    bool operator*(const InteractionContext& context);

    char get_symbol() const override;
};
