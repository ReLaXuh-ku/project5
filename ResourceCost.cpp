#include "ResourceCost.h"

#include "ResourceStorage.h"

ResourceCost::ResourceCost(int wood, int stone)
    : wood_cost(wood),
    stone_cost(stone)
{
}

int ResourceCost::get_wood_cost() const
{
    return wood_cost;
}

int ResourceCost::get_stone_cost() const
{
    return stone_cost;
}

bool ResourceCost::is_valid() const
{
    return wood_cost >= 0 && stone_cost >= 0;
}

bool ResourceCost::can_pay(const ResourceStorage& storage) const
{
    if (!is_valid())
    {
        return false;
    }

    return storage.can_afford(ResourceType::wood, wood_cost) &&
        storage.can_afford(ResourceType::stone, stone_cost);
}

bool ResourceCost::try_pay(ResourceStorage& storage) const
{
    if (!can_pay(storage))
    {
        return false;
    }

    // Сначала проверяем наличие обоих ресурсов,
    // поэтому при недостатке одного из них списания не будет.
    if (wood_cost > 0 &&
        !storage.remove_resource(ResourceType::wood, wood_cost))
    {
        return false;
    }

    if (stone_cost > 0 &&
        !storage.remove_resource(ResourceType::stone, stone_cost))
    {
        // Возвращаем древесину, если списание камня неожиданно не удалось.
        if (wood_cost > 0)
        {
            storage.add_resource(ResourceType::wood, wood_cost);
        }

        return false;
    }

    return true;
}
