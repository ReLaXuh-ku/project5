#pragma once

#include <chrono>
#include <string>
#include <utility>

enum class LogLevel { info, error };
enum class LogSource { user, unit, building, combat, environment, system, load, save };

struct LogEvent
{
    std::chrono::system_clock::time_point timestamp;
    LogLevel level;
    LogSource source;
    std::string message;

    LogEvent(LogLevel level, LogSource source, std::string message)
        : timestamp(std::chrono::system_clock::now()), level(level),
          source(source), message(std::move(message)) {}
};
