#pragma once

#include "LogEvent.h"

class Command {
public:
    virtual ~Command() = default;

    virtual bool execute() = 0;
    // Future Undo implementations can override this single source of truth.
    virtual bool is_undoable() const { return true; }
    LogLevel get_log_level() const { return is_undoable() ? LogLevel::info : LogLevel::error; }
};
