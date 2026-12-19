#include <cstdio>
#include <exception>
#include <stdexcept>

#include "config.hpp"
#include "csv_logger.hpp"
#include "event_log.hpp"
#include "protection/checkpoint.hpp"
#include "protection/watchdog.hpp"
#include "worker.hpp"

int main(int argc, char** argv)
{
    using namespace ftpid;

    WorkerArgument worker;
    const bool is_worker = argc > 1 && WorkerArgument::parse(argv[argc - 1], worker);
    if (is_worker) --argc;

    Config config;
    try
    {
        if (!parse_command_line(argc, argv, config))
        {
            std::fputs(usage().c_str(), stdout);
            return kSuccess;
        }
    }
    catch (const std::invalid_argument& error)
    {
        std::fprintf(stderr, "Neispravni parametri: %s\n", error.what());
        return kBadParameters;
    }

    try
    {
        EventLog events(config.log + ".events.csv");
        if (is_worker)
        {
            if (worker.restarted) config.resume = true;
            const Heartbeat heartbeat(worker.event);
            return run_worker(config, events, &heartbeat);
        }

        if (!config.resume)
        {
            events.clear();
            CheckpointStore(config.log + ".ckpt", false, events).clear();
        }
        write_text_file(config.log + ".cfg", config.to_string());
        return config.protections.watchdog ? run_watchdog(config, events)
                                           : run_worker(config, events, nullptr);
    }
    catch (const std::exception& error)
    {
        std::fprintf(stderr, "Greska: %s\n", error.what());
        return kRuntimeError;
    }
}
