#pragma once

#include "config.hpp"
#include "event_log.hpp"
#include "protection/watchdog.hpp"

namespace ftpid
{

int run_worker(const Config& config, const EventLog& events, const Heartbeat* heartbeat);

}
