#pragma once

#include <string>

#include "GameMemento.h"

class GameLoader
{
public:
    GameMemento load(const std::string& filename) const;
};
