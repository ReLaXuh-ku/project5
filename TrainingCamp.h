#pragma once

#include "NeutralObject.h"

class TrainingCamp : public NeutralObject
{
public:
    explicit TrainingCamp(COORD position);

    bool operator/(const InteractionContext& context);

    char get_symbol() const override;
};
