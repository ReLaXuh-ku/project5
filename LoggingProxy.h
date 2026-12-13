#pragma once
#include "ILogger.h"
#include "ILogObserver.h"
#include "LogMediator.h"
#include <mutex>
#include <memory>
class LoggingProxy : public ILogger, public ILogObserver
{
    LogMediator& mediator;
    std::unique_ptr<ILogger> logger;
    std::shared_ptr<ILogFormatter> formatter;
    std::mutex mutex;
public:
    explicit LoggingProxy(LogMediator& mediator, std::unique_ptr<ILogger> logger);
    ~LoggingProxy() override;
    void attach(const std::shared_ptr<LoggingProxy>& self);
    void log(const LogEvent& event) override;
    void set_formatter(std::shared_ptr<ILogFormatter> formatter) override;
    void set_logger(std::unique_ptr<ILogger> logger);
    void on_log_event(const LogEvent& event) override;
};
