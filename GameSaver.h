#pragma once

#include <filesystem>

#include "GameMemento.h"

class GameSaver
{
public:
    void save(const std::filesystem::path& target, const GameMemento& memento) const;
};
