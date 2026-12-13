#include "TreasureChest.h"

#include <memory>

#include "TreasureChestStrategy.h"

TreasureChest::TreasureChest(COORD position)
    : NeutralObject(
        position,
        std::make_unique<TreasureChestStrategy>()
    )
{
}

bool TreasureChest::operator+(
    const InteractionContext& context
    )
{
    return interact(context);
}

char TreasureChest::get_symbol() const
{
    return 'S';
}
