#pragma once

#include "ResourceType.h"

class ResourceStorage
{
private:
    friend class Game;
    int capacity;
    int wood_amount;
    int stone_amount;

public:
    explicit ResourceStorage(int capacity = 0);

    int get_capacity() const;
    int get_total_amount() const;
    int get_free_capacity() const;

    int get_amount(ResourceType type) const;

    bool set_capacity(int new_capacity);

    int add_resource(ResourceType type, int amount);
    int remove_resource(ResourceType type, int amount);

    int transfer_to(
        ResourceStorage& destination,
        ResourceType type,
        int amount
    );

    bool can_afford(ResourceType type, int amount) const;
};
