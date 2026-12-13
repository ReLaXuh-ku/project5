#pragma once

class ResourceStorage;

class ResourceCost
{
private:
    int wood_cost;
    int stone_cost;

public:
    ResourceCost(int wood, int stone);

    int get_wood_cost() const;
    int get_stone_cost() const;

    bool is_valid() const;

    bool can_pay(const ResourceStorage& storage) const;
    bool try_pay(ResourceStorage& storage) const;
};
