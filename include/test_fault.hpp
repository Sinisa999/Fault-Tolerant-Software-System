#pragma once

#include <cstdint>
#include <string>

#include "controller.hpp"

namespace ftpid
{

class TestFault : public LoopExtension
{
public:
    TestFault(const std::string& text, double overrun_seconds);

    void before_iteration(SystemState& state) override;

private:
    enum class Kind { None, Hang, Overrun, Crash };
    Kind kind_ = Kind::None;
    std::uint64_t iteration_ = 0;
    double overrun_seconds_;
};

}
