#include "Loggers.h"
#include "LogFormatters.h"
#include "LogErrorReporter.h"
#include <exception>
#include <stdexcept>
#include <utility>

namespace
{
    bool file_has_csv_header(const std::string& path)
    {
        std::ifstream input(path);
        std::string line;
        const CsvFormatter formatter;
        while (std::getline(input, line))
        {
            if (!line.empty() && line.back() == '\r')
            {
                line.pop_back();
            }
            if (line == formatter.header())
            {
                return true;
            }
        }
        return false;
    }
}

ConsoleLogger::ConsoleLogger(std::ostream& output)
    : formatter(std::make_shared<TextFormatter>()),
    output(output),
    header_written(false)
{
}
void ConsoleLogger::log(const LogEvent& event)
{
    try
    {
        std::lock_guard<std::mutex> lock(mutex);
        output << formatter->format(event) << '\n';
        output.flush();
        if (!output)
        {
            report_log_error("ConsoleLogger", "failed to write to console stream");
        }
    }
    catch (const std::exception& error)
    {
        report_log_error("ConsoleLogger", error.what());
    }
    catch (...)
    {
        report_log_error("ConsoleLogger", "unknown write or formatter exception");
    }
}
void ConsoleLogger::set_formatter(std::shared_ptr<ILogFormatter> value)
{
    if (!value) throw std::invalid_argument("Formatter cannot be null");
    std::lock_guard<std::mutex> lock(mutex);
    const std::string header = value->header();
    formatter = std::move(value);
    if (!header.empty() && !header_written)
    {
        output << header << '\n';
        output.flush();
        if (output)
        {
            header_written = true;
        }
        else
        {
            report_log_error("ConsoleLogger", "failed to write formatter header");
        }
    }
}
FileLogger::FileLogger(const std::string& path)
    : formatter(std::make_shared<TextFormatter>()),
    header_written(false),
    output(path, std::ios::out | std::ios::app)
{
    if (!output.is_open())
    {
        report_log_error("FileLogger", "could not open configured log file");
        throw std::runtime_error("Could not open log file: " + path);
    }
    header_written = file_has_csv_header(path);
}
void FileLogger::log(const LogEvent& event)
{
    try
    {
        std::lock_guard<std::mutex> lock(mutex);
        output << formatter->format(event) << '\n';
        output.flush();
        if (!output)
        {
            report_log_error("FileLogger", "failed to write log file");
        }
    }
    catch (const std::exception& error)
    {
        report_log_error("FileLogger", error.what());
    }
    catch (...)
    {
        report_log_error("FileLogger", "unknown write or formatter exception");
    }
}
void FileLogger::set_formatter(std::shared_ptr<ILogFormatter> value)
{
    if (!value) throw std::invalid_argument("Formatter cannot be null");
    std::lock_guard<std::mutex> lock(mutex);
    const std::string header = value->header();
    formatter = std::move(value);
    if (!header.empty() && !header_written)
    {
        output << header << '\n';
        output.flush();
        if (output)
        {
            header_written = true;
        }
        else
        {
            report_log_error("FileLogger", "failed to write formatter header");
        }
    }
}
