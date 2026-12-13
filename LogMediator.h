#pragma once
#include "ILogObserver.h"
#include <memory>
#include <mutex>
#include <vector>
class LogMediator
{
    std::mutex mutex;
    std::vector<std::weak_ptr<ILogObserver>> observers;
public:
    bool subscribe(const std::shared_ptr<ILogObserver>& observer);
    void unsubscribe(const ILogObserver* observer);
    void notify(const LogEvent& event);
};
