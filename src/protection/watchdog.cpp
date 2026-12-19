#include "protection/watchdog.hpp"

#include <cinttypes>
#include <cstdio>
#include <stdexcept>

#ifdef _WIN32

#include <chrono>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace ftpid
{

namespace
{

using Clock = std::chrono::steady_clock;

double ms_since(Clock::time_point start)
{
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

class Handle
{
public:
    explicit Handle(HANDLE value) : value_(value)
    {
        if (!value_) throw std::runtime_error("Windows objekat nije napravljen");
    }
    ~Handle() { CloseHandle(value_); }
    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;
    HANDLE get() const { return value_; }

private:
    HANDLE value_;
};

HANDLE create_event()
{
    SECURITY_ATTRIBUTES inheritable{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
    return CreateEventW(&inheritable, FALSE, FALSE, nullptr);
}

HANDLE create_job()
{
    HANDLE job = CreateJobObjectW(nullptr, nullptr);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION info{};
    info.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if (job) SetInformationJobObject(job, JobObjectExtendedLimitInformation, &info, sizeof info);
    return job;
}

HANDLE start_worker(HANDLE job, HANDLE event, bool restarted)
{
    wchar_t path[32768];
    const DWORD length = GetModuleFileNameW(nullptr, path, 32768);
    if (length == 0 || length == 32768) throw std::runtime_error("putanja programa nije poznata");
    std::wstring command = GetCommandLineW();
    command += L" --worker=" + std::to_wstring(restarted ? 1 : 0) + L"," +
               std::to_wstring(reinterpret_cast<std::uintptr_t>(event));

    STARTUPINFOW startup{};
    startup.cb = sizeof startup;
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(path, command.data(), nullptr, nullptr, TRUE, CREATE_SUSPENDED, nullptr,
                        nullptr, &startup, &process))
        throw std::runtime_error("radni proces nije pokrenut");
    AssignProcessToJobObject(job, process.hProcess);
    ResumeThread(process.hThread);
    CloseHandle(process.hThread);
    return process.hProcess;
}

}

void Heartbeat::signal() const { SetEvent(event_); }

int run_watchdog(const Config& config, const EventLog& events)
{
    const ProtectionParams& params = config.protection;
    const Handle job(create_job());
    const Handle heartbeat(create_event());
    const auto to_ms = [](double seconds) { return static_cast<DWORD>(seconds * 1e3 + 0.5); };

    std::string failure;
    double detection_ms = 0.0;
    Clock::time_point detected;

    for (int restarts = 0;; ++restarts)
    {
        ResetEvent(heartbeat.get());
        const Handle worker(start_worker(job.get(), heartbeat.get(), restarts > 0));
        const HANDLE handles[] = {worker.get(), heartbeat.get()};
        auto last_signal = Clock::now();
        bool started = false;

        for (;;)
        {
            const DWORD timeout = to_ms(started ? params.watchdog_timeout : params.watchdog_startup);
            const DWORD result = WaitForMultipleObjects(2, handles, FALSE, timeout);

            if (result == WAIT_OBJECT_0 + 1)
            {
                last_signal = Clock::now();
                if (!started && !failure.empty())
                {
                    char detail[128];
                    std::snprintf(detail, sizeof detail,
                                  "reason=%s;detection_ms=%.1f;recovery_ms=%.1f", failure.c_str(),
                                  detection_ms, ms_since(detected));
                    events.write("watchdog", "restarted", detail);
                }
                started = true;
                continue;
            }

            detected = Clock::now();
            detection_ms = ms_since(last_signal);
            if (result == WAIT_OBJECT_0)
            {
                DWORD code = 0;
                GetExitCodeProcess(worker.get(), &code);
                if (code == kSuccess || code == kBadParameters || code == kSafeStop)
                    return static_cast<int>(code);
                failure = "crash";
            }
            else if (result == WAIT_TIMEOUT)
            {
                failure = "timeout";
                TerminateProcess(worker.get(), kRuntimeError);
                WaitForSingleObject(worker.get(), INFINITE);
            }
            else
            {
                throw std::runtime_error("cekanje na radni proces nije uspelo");
            }
            break;
        }

        events.write("watchdog", failure);
        if (restarts >= params.watchdog_max_restarts)
        {
            events.write("watchdog", "gave_up");
            std::fprintf(stderr, "Watchdog: radni proces ne moze da se oporavi (%s).\n",
                         failure.c_str());
            return kWatchdogGaveUp;
        }
    }
}

#else

namespace ftpid
{

void Heartbeat::signal() const {}

int run_watchdog(const Config&, const EventLog&)
{
    throw std::runtime_error("watchdog je podrzan samo na Windowsu");
}

#endif

bool WorkerArgument::parse(const std::string& text, WorkerArgument& result)
{
    int restarted = 0;
    std::uintptr_t event = 0;
    if (std::sscanf(text.c_str(), "--worker=%d,%" SCNuPTR, &restarted, &event) != 2) return false;
    result.restarted = restarted != 0;
    result.event = reinterpret_cast<void*>(event);
    return true;
}

}
