#include "ResourceStorage.h"

#include <algorithm>

ResourceStorage::ResourceStorage(int capacity)
    : capacity((std::max)(0, capacity)),
    wood_amount(0),
    stone_amount(0)
{
}

int ResourceStorage::get_capacity() const
{
    return capacity;
}

int ResourceStorage::get_total_amount() const
{
    return wood_amount + stone_amount;
}

int ResourceStorage::get_free_capacity() const
{
    return capacity - get_total_amount();
}

int ResourceStorage::get_amount(ResourceType type) const
{
    switch (type)
    {
    case ResourceType::wood:
        return wood_amount;

    case ResourceType::stone:
        return stone_amount;

    default:
        return 0;
    }
}

bool ResourceStorage::set_capacity(int new_capacity)
{
    if (new_capacity < 0 ||
        new_capacity < get_total_amount())
    {
        return false;
    }

    capacity = new_capacity;
    return true;
}

int ResourceStorage::add_resource(ResourceType type, int amount)
{
    if (amount <= 0)
    {
        return 0;
    }

    const int accepted_amount =
        (std::min)(amount, get_free_capacity());

    if (accepted_amount <= 0)
    {
        return 0;
    }

    switch (type)
    {
    case ResourceType::wood:
        wood_amount += accepted_amount;
        break;

    case ResourceType::stone:
        stone_amount += accepted_amount;
        break;

    default:
        return 0;
    }

    return accepted_amount;
}

int ResourceStorage::remove_resource(ResourceType type, int amount)
{
    if (amount <= 0 || !can_afford(type, amount))
    {
        return 0;
    }

    switch (type)
    {
    case ResourceType::wood:
        wood_amount -= amount;
        return amount;

    case ResourceType::stone:
        stone_amount -= amount;
        return amount;

    default:
        return 0;
    }
}

int ResourceStorage::transfer_to(
    ResourceStorage& destination,
    ResourceType type,
    int amount
)
{
    if (&destination == this || amount <= 0)
    {
        return 0;
    }

    const int transferable_amount = (std::min)(
        amount,
        (std::min)(
            get_amount(type),
            destination.get_free_capacity()
            )
        );

    if (transferable_amount <= 0)
    {
        return 0;
    }

    if (!remove_resource(type, transferable_amount))
    {
        return 0;
    }

    const int transferred_amount =
        destination.add_resource(type, transferable_amount);

    // ¬озвращаем ресурсы, если принимающее хранилище не смогло
    // прин€ть всЄ количество.
    if (transferred_amount < transferable_amount)
    {
        add_resource(
            type,
            transferable_amount - transferred_amount
        );
    }

    return transferred_amount;
}

bool ResourceStorage::can_afford(ResourceType type, int amount) const
{
    if (amount < 0)
    {
        return false;
    }

    return get_amount(type) >= amount;
}
