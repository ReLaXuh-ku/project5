#pragma once

#include "Command.h"

#include <string>

class SaveCommand : public Command
{
private:
    std::string filename;

public:
    explicit SaveCommand(std::string filename);

    bool execute() override;
    bool should_record_history() const override { return false; }
    const std::string& get_filename() const { return filename; }
};
