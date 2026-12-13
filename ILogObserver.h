#pragma once
#include "LogEvent.h"
class ILogObserver
{
public:
    virtual ~ILogObserver() = default;
    virtual void on_log_event(const LogEvent& event) = 0;
};
