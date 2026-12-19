#include "worker.hpp"

#include <cstdio>
#include <exception>
#include <optional>

#include "controller.hpp"
#include "csv_logger.hpp"
#include "periodic_timer.hpp"
#include "pid.hpp"
#include "protection/checkpoint.hpp"
#include "protection/input_validation.hpp"
#include "protection/recovery_blocks.hpp"
#include "protection/safe_stop.hpp"
#include "test_fault.hpp"

namespace ftpid
{

int run_worker(const Config& config, const EventLog& events, const Heartbeat* heartbeat)
{
    const Protections& enabled = config.protections;

    Pid primary(config.pid, config.period);
    IncrementalPid alternate(config.pid, config.period);
    RecoveryBlock recovery(primary, alternate,
                           AcceptanceTest(config.pid, config.period,
                                          config.protection.max_control_change),
                           events);
    IController& controller = enabled.recovery ? static_cast<IController&>(recovery) : primary;
    ControlLoop loop(config, controller);

    CheckpointStore store(config.log + ".ckpt", enabled.crc, events);
    if (config.resume)
    {
        std::optional<SystemState> saved;
        if (enabled.checkpoint) saved = store.load();
        if (saved)
        {
            loop.restore(*saved);
            events.set_iteration(static_cast<std::int64_t>(saved->iteration));
            events.write("checkpoint", "restored");
        }
        else
        {
            events.set_iteration(0);
            events.write("worker", "started_from_beginning");
        }
    }

    const std::uint64_t first = loop.state().iteration;
    std::optional<CsvLogger> logger;
    if (first > 0)
        logger.emplace(config.log, first);
    else
        logger.emplace(config.log);

    TestFault fault(config.resume ? "none" : config.fault, 3.0 * config.protection.watchdog_timeout);
    InputValidation validation(config.protection, events);
    const bool dynamic = config.checkpoint_mode == "dynamic";
    CheckpointSchedule checkpoint(
        store, dynamic ? static_cast<std::uint64_t>(config.protection.checkpoint_interval) : 0,
        [&logger] { logger->flush(); });
    if (config.fault != "none") loop.add_extension(fault);
    if (enabled.validation) loop.add_extension(validation);
    if (enabled.checkpoint && first == 0) store.save(loop.state());

    std::optional<PeriodicTimer> timer;
    if (config.realtime) timer.emplace(config.period);

    Sample last;
    std::string stop_reason;
    try
    {
        while (!loop.finished())
        {
            events.set_iteration(static_cast<std::int64_t>(loop.state().iteration));
            last = loop.step();
            logger->write(last);
            if (enabled.checkpoint) checkpoint.after_iteration(loop.state());
            if (heartbeat) heartbeat->signal();
            if (timer) timer->wait_next();
        }
    }
    catch (const SafeStop& error)
    {
        stop_reason = error.what();
    }
    catch (const std::exception& error)
    {
        if (!enabled.validation) throw;
        stop_reason = std::string("izuzetak: ") + error.what();
    }

    if (!stop_reason.empty())
    {
        const SystemState state = loop.state();
        logger->write({state.iteration, static_cast<double>(state.iteration) * config.period,
                       last.setpoint, state.motor.omega, 0.0});
        logger->close();
        events.write("worker", "safe_stop", stop_reason);
        std::fprintf(stderr, "Bezbedno zaustavljanje u iteraciji %llu: %s\n",
                     static_cast<unsigned long long>(state.iteration), stop_reason.c_str());
        return kSafeStop;
    }
    logger->close();

    std::printf("Iteracija: %llu, poslednji setpoint: %.3f rad/s, izlaz: %.3f rad/s\n",
                static_cast<unsigned long long>(loop.total_iterations()), last.setpoint,
                last.output);
    if (timer)
        std::printf("Prekoracenja perioda: %llu, najvece kasnjenje: %.3f ms\n",
                    static_cast<unsigned long long>(timer->overruns()),
                    timer->max_lateness() * 1e3);
    if (enabled.recovery)
        std::printf("Iteracija sa alternativnim PID-om: %llu\n",
                    static_cast<unsigned long long>(recovery.recoveries()));
    std::printf("Log: %s\n", config.log.c_str());
    return kSuccess;
}

}
