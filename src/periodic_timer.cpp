#include "periodic_timer.hpp"

#include <algorithm>
#include <stdexcept>
#include <thread>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
#endif
#endif

namespace ftpid 
{

PeriodicTimer::PeriodicTimer(double period_seconds): period_(std::chrono::duration_cast<Clock::duration>( std::chrono::duration<double>(period_seconds))) 
{
#ifdef _WIN32
    handle_ = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
    if (!handle_) throw std::runtime_error("tajmer visoke rezolucije nije dostupan");
#endif
    next_ = Clock::now() + period_;
}

PeriodicTimer::~PeriodicTimer() 
{
#ifdef _WIN32
    CloseHandle(handle_);
#endif
}

void PeriodicTimer::wait_next() 
{
    const auto now = Clock::now();
    if (now > next_)
        ++overruns_;
    else
        sleep_for(next_ - now);
    const std::chrono::duration<double> lateness = Clock::now() - next_;
    max_lateness_ = std::max(max_lateness_, lateness.count());
    next_ += period_;
}

void PeriodicTimer::sleep_for(Clock::duration duration) 
{
#ifdef _WIN32
    LARGE_INTEGER due;
    due.QuadPart =
        -(std::chrono::duration_cast<std::chrono::nanoseconds>(duration).count() / 100 + 1);
    if (!SetWaitableTimer(handle_, &due, 0, nullptr, nullptr, FALSE) || WaitForSingleObject(handle_, INFINITE) != WAIT_OBJECT_0)
        throw std::runtime_error("cekanje na tajmer nije uspelo");
#else
    std::this_thread::sleep_for(duration);
#endif
}

}
