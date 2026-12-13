#include "LogMediator.h"
#include "LogErrorReporter.h"
#include <algorithm>
#include <exception>
bool LogMediator::subscribe(const std::shared_ptr<ILogObserver>& observer)
{
    if (!observer) return false;
    std::lock_guard<std::mutex> lock(mutex);
    for (const auto& weak : observers) { auto item = weak.lock(); if (item && item.get() == observer.get()) return false; }
    observers.push_back(observer); return true;
}
void LogMediator::unsubscribe(const ILogObserver* observer)
{
    std::lock_guard<std::mutex> lock(mutex);
    observers.erase(std::remove_if(observers.begin(), observers.end(), [observer](const auto& weak) { auto item = weak.lock(); return !item || item.get() == observer; }), observers.end());
}
void LogMediator::notify(const LogEvent& event)
{
    std::vector<std::shared_ptr<ILogObserver>> copy;
    { std::lock_guard<std::mutex> lock(mutex); for (auto it = observers.begin(); it != observers.end();) { auto item = it->lock(); if (!item) it = observers.erase(it); else { copy.push_back(std::move(item)); ++it; } } }
    for (const auto& item : copy)
    {
        try
        {
            item->on_log_event(event);
        }
        catch (const std::exception& error)
        {
            report_log_error("LogMediator observer", error.what());
        }
        catch (...)
        {
            report_log_error("LogMediator observer", "unknown observer exception");
        }
    }
}
