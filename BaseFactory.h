#pragma once

#include <memory>

#include "Base.h"

class BaseFactory
{
public:
    std::shared_ptr<Base> create_base(
        GameMediator& mediator,
        COORD position,
        bool is_player
    ) const;
};
