#pragma once

#include <iosfwd>
#include <mutex>
#include <string>
#include <vector>

#include "Observer.h"

class GameEventLog : public Observer
{
private:
    mutable std::mutex entries_mutex;
    std::vector<std::string> entries;

    static std::mutex output_mutex;

    static std::string format_event(const GameEvent& event);

public:
    void on_game_event(const GameEvent& event) override;

    std::vector<std::string> get_entries() const;
    void clear();
    void print(std::ostream& output) const;
};
