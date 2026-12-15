#include "LogFormatters.h"
#include <ctime>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace
{
const char* level_name(LogLevel level) { return level == LogLevel::info ? "info" : "error"; }
const char* source_name(LogSource source)
{
    switch (source) { case LogSource::user: return "user"; case LogSource::unit: return "unit";
    case LogSource::building: return "building"; case LogSource::combat: return "combat";
    case LogSource::environment: return "environment"; case LogSource::load: return "load";
    case LogSource::save: return "save";
    default: return "system"; }
}
std::string time_string(const LogEvent& event)
{
    const std::time_t value = std::chrono::system_clock::to_time_t(event.timestamp);
    const auto milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(
        event.timestamp.time_since_epoch()).count() % 1000;
    std::tm tm_value{};
    gmtime_s(&tm_value, &value);
    std::ostringstream out;
    out << std::put_time(&tm_value, "%Y-%m-%dT%H:%M:%S")
        << '.' << std::setw(3) << std::setfill('0') << milliseconds << 'Z';
    return out.str();
}
std::string json_escape(const std::string& value)
{
    std::ostringstream out;
    for (unsigned char ch : value)
        switch (ch) { case '"': out << "\\\""; break; case '\\': out << "\\\\"; break;
        case '\b': out << "\\b"; break; case '\f': out << "\\f"; break; case '\n': out << "\\n"; break;
        case '\r': out << "\\r"; break; case '\t': out << "\\t"; break;
        default: if (ch < 0x20) out << "\\u" << std::hex << std::setw(4) << std::setfill('0') << static_cast<int>(ch) << std::dec;
                 else out << static_cast<char>(ch); }
    return out.str();
}
std::string csv(const std::string& value)
{
    std::string single_line;
    single_line.reserve(value.size());
    for (std::size_t index = 0; index < value.size(); ++index)
    {
        if (value[index] == '\r')
        {
            if (index + 1 < value.size() && value[index + 1] == '\n')
            {
                ++index;
            }
            single_line += "\\n";
        }
        else if (value[index] == '\n')
        {
            single_line += "\\n";
        }
        else
        {
            single_line += value[index];
        }
    }
    if (single_line.find_first_of(",\"") == std::string::npos) return single_line;
    std::string escaped = "\"";
    for (char ch : single_line) { if (ch == '"') escaped += "\"\""; else escaped += ch; }
    return escaped + '"';
}
std::string single_line(const std::string& value)
{
    std::string escaped;
    escaped.reserve(value.size());
    for (std::size_t index = 0; index < value.size(); ++index)
    {
        if (value[index] == '\r')
        {
            if (index + 1 < value.size() && value[index + 1] == '\n')
            {
                ++index;
            }
            escaped += "\\n";
        }
        else if (value[index] == '\n')
        {
            escaped += "\\n";
        }
        else
        {
            escaped += value[index];
        }
    }
    return escaped;
}
}
std::string TextFormatter::format(const LogEvent& e) const { return time_string(e) + " [" + level_name(e.level) + "] [" + source_name(e.source) + "] " + single_line(e.message); }
std::string JsonFormatter::format(const LogEvent& e) const { return "{\"timestamp\":\"" + time_string(e) + "\",\"level\":\"" + level_name(e.level) + "\",\"source\":\"" + source_name(e.source) + "\",\"message\":\"" + json_escape(e.message) + "\"}"; }
std::string CsvFormatter::format(const LogEvent& e) const { return csv(time_string(e)) + ',' + csv(level_name(e.level)) + ',' + csv(source_name(e.source)) + ',' + csv(e.message); }
std::string CsvFormatter::header() const { return "timestamp,level,source,message"; }
std::shared_ptr<ILogFormatter> FormatterFactory::create(const std::string& id)
{
    if (id == "text") return std::make_shared<TextFormatter>();
    if (id == "json") return std::make_shared<JsonFormatter>();
    if (id == "csv") return std::make_shared<CsvFormatter>();
    throw std::invalid_argument("Unknown log formatter: " + id);
}
