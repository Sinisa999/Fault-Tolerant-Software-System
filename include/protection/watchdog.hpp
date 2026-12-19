#pragma once

#include <string>

#include "config.hpp"
#include "event_log.hpp"

namespace ftpid
{

enum ExitCode
{
    kSuccess = 0,
    kRuntimeError = 1,
    kBadParameters = 2,
    kSafeStop = 3,
    kWatchdogGaveUp = 4
};

class Heartbeat
{
public:
    explicit Heartbeat(void* event) : event_(event) {}
    void signal() const;

private:
    void* event_;
};

struct WorkerArgument
{
    bool restarted = false;
    void* event = nullptr;
    static bool parse(const std::string& text, WorkerArgument& result);
};

int run_watchdog(const Config& config, const EventLog& events);

}
