#pragma once

#include <chrono>
#include <cstdint>

namespace ftpid 
{

class PeriodicTimer 
{
public:
    explicit PeriodicTimer(double period_seconds);
    ~PeriodicTimer();
    PeriodicTimer(const PeriodicTimer&) = delete;
    PeriodicTimer& operator=(const PeriodicTimer&) = delete;

    void wait_next();

    std::uint64_t overruns() const { return overruns_; }
    double max_lateness() const { return max_lateness_; }

private:
    using Clock = std::chrono::steady_clock;
    void sleep_for(Clock::duration duration);

    void* handle_ = nullptr;
    Clock::duration period_;
    Clock::time_point next_;
    std::uint64_t overruns_ = 0;
    double max_lateness_ = 0.0;
};

}
