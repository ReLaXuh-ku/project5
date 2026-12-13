#include "LoggingProxy.h"
#include "LogFormatters.h"
#include "LogErrorReporter.h"
#include <exception>
#include <stdexcept>
LoggingProxy::LoggingProxy(LogMediator& mediator, std::unique_ptr<ILogger> logger)
    : mediator(mediator), logger(std::move(logger)), formatter(std::make_shared<TextFormatter>())
{
    if (!this->logger) throw std::invalid_argument("Logger cannot be null");
    this->logger->set_formatter(formatter);
}
LoggingProxy::~LoggingProxy() { mediator.unsubscribe(this); }
void LoggingProxy::attach(const std::shared_ptr<LoggingProxy>& self) { if (!mediator.subscribe(self)) throw std::runtime_error("Could not subscribe logging proxy"); }
void LoggingProxy::log(const LogEvent& event) { on_log_event(event); }
void LoggingProxy::on_log_event(const LogEvent& event)
{
    try
    {
        std::lock_guard<std::mutex> lock(mutex);
        if (logger) logger->log(event);
    }
    catch (const std::exception& error)
    {
        report_log_error("LoggingProxy", error.what());
    }
    catch (...)
    {
        report_log_error("LoggingProxy", "unknown logger exception");
    }
}
void LoggingProxy::set_formatter(std::shared_ptr<ILogFormatter> value)
{
    if (!value) throw std::invalid_argument("Formatter cannot be null");
    std::lock_guard<std::mutex> lock(mutex);
    logger->set_formatter(value); formatter = std::move(value);
}
void LoggingProxy::set_logger(std::unique_ptr<ILogger> value)
{
    if (!value) throw std::invalid_argument("Logger cannot be null");
    std::lock_guard<std::mutex> lock(mutex);
    value->set_formatter(formatter); logger = std::move(value);
}
