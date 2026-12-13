#pragma once
#include "ILogger.h"
#include <fstream>
#include <mutex>
#include <ostream>
class ConsoleLogger : public ILogger
{
    std::shared_ptr<ILogFormatter> formatter; std::mutex mutex; std::ostream& output;
    bool header_written;
public:
    explicit ConsoleLogger(std::ostream& output);
    void log(const LogEvent& event) override;
    void set_formatter(std::shared_ptr<ILogFormatter> formatter) override;
};
class FileLogger : public ILogger
{
    std::shared_ptr<ILogFormatter> formatter; std::mutex mutex;
    bool header_written; std::ofstream output;
public:
    explicit FileLogger(const std::string& path);
    void log(const LogEvent& event) override;
    void set_formatter(std::shared_ptr<ILogFormatter> formatter) override;
};
class NullLogger : public ILogger
{
public:
    void log(const LogEvent&) override {}
    void set_formatter(std::shared_ptr<ILogFormatter>) override {}
};
