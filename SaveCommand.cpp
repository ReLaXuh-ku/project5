#include "SaveCommand.h"

#include <utility>

SaveCommand::SaveCommand(std::string filename)
    : filename(std::move(filename))
{
}

bool SaveCommand::execute()
{
    return true;
}
