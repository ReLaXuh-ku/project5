#pragma once
#include <string>
#include "LogEvent.h"
class ILogFormatter
{
public:
    virtual ~ILogFormatter() = default;
    virtual std::string format(const LogEvent& event) const = 0;
    virtual std::string header() const { return {}; }
};
