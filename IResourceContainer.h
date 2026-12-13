#pragma once

#include "ResourceStorage.h"

class IResourceContainer
{
public:
    virtual ~IResourceContainer() = default;

    virtual bool is_player_owner() const = 0;

    virtual ResourceStorage& get_storage() = 0;
    virtual const ResourceStorage& get_storage() const = 0;
};
