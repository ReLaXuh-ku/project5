#pragma once

#include <Windows.h>
#include <cstdio>

// Diagnostic path deliberately bypasses loggers, observers and log files.
inline void report_log_error(const char* component, const char* detail) noexcept
{
    char message[1024]{};
    const int written = std::snprintf(
        message,
        sizeof(message),
        "[logging error] %s: %s\n",
        component != nullptr ? component : "unknown component",
        detail != nullptr ? detail : "unknown error"
    );

    if (written >= 0)
    {
        OutputDebugStringA(message);
    }
}
