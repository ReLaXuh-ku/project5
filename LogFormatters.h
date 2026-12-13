#pragma once
#include "ILogFormatter.h"
#include <memory>
#include <string>
class TextFormatter : public ILogFormatter { public: std::string format(const LogEvent& event) const override; };
class JsonFormatter : public ILogFormatter { public: std::string format(const LogEvent& event) const override; };
class CsvFormatter : public ILogFormatter
{
public:
    std::string format(const LogEvent& event) const override;
    std::string header() const override;
};
class FormatterFactory
{
public:
    static std::shared_ptr<ILogFormatter> create(const std::string& identifier);
};
