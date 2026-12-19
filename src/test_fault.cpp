#include "test_fault.hpp"

#include <chrono>
#include <cstdlib>
#include <stdexcept>
#include <thread>

namespace ftpid
{

TestFault::TestFault(const std::string& text, double overrun_seconds)
    : overrun_seconds_(overrun_seconds)
{
    if (text == "none") return;
    const auto colon = text.find(':');
    const std::string kind = text.substr(0, colon);
    const std::string number = colon == std::string::npos ? "" : text.substr(colon + 1);
    if (kind == "hang")
        kind_ = Kind::Hang;
    else if (kind == "overrun")
        kind_ = Kind::Overrun;
    else if (kind == "crash")
        kind_ = Kind::Crash;
    if (kind_ == Kind::None || number.empty() || number.size() > 9 ||
        number.find_first_not_of("0123456789") != std::string::npos)
        throw std::invalid_argument("fault: ocekivano none, hang:K, overrun:K ili crash:K");
    iteration_ = std::stoull(number);
}

void TestFault::before_iteration(SystemState& state)
{
    if (kind_ == Kind::None || state.iteration != iteration_) return;
    if (kind_ == Kind::Crash) std::_Exit(99);
    if (kind_ == Kind::Overrun)
        std::this_thread::sleep_for(std::chrono::duration<double>(overrun_seconds_));
    while (kind_ == Kind::Hang) std::this_thread::sleep_for(std::chrono::milliseconds(1));
}

}
