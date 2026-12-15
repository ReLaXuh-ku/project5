#pragma once

#include "LogEvent.h"


class Command {
public:
    virtual ~Command() = default;

    virtual bool execute() = 0;
    virtual bool replaces_game_state() const { return false; }
    virtual bool should_record_history() const { return true; }
    // Future Undo implementations can override this single source of truth.
    virtual bool is_undoable() const { return true; }
    LogLevel get_log_level() const { return is_undoable() ? LogLevel::info : LogLevel::error; }
};
