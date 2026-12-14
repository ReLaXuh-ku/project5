#pragma once

#include <memory>
#include <Windows.h>

#include "InteractionStrategy.h"

class NeutralObject
{
private:
    friend class Game;
    std::unique_ptr<InteractionStrategy> strategy;
    bool active;

protected:
    COORD position;

    NeutralObject(
        COORD position,
        std::unique_ptr<InteractionStrategy> strategy
    );

public:
    virtual ~NeutralObject() = default;

    NeutralObject(const NeutralObject&) = delete;
    NeutralObject& operator=(const NeutralObject&) = delete;

    NeutralObject(NeutralObject&&) noexcept = default;
    NeutralObject& operator=(NeutralObject&&) noexcept = default;

    bool interact(const InteractionContext& context);

    bool is_active() const;

    COORD get_position() const;

    virtual char get_symbol() const = 0;
};
