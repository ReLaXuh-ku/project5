#pragma once
#include <memory>
#include "LogEvent.h"
class ILogFormatter;
class ILogger
{
public:
    virtual ~ILogger() = default;
    virtual void log(const LogEvent& event) = 0;
    virtual void set_formatter(std::shared_ptr<ILogFormatter> formatter) = 0;
};
