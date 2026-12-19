#include "protection/recovery_blocks.hpp"

#include <cmath>

#include "protection/safe_stop.hpp"

namespace ftpid
{

AcceptanceTest::AcceptanceTest(const PidParams& params, double period, double max_change)
    : params_(params), period_(period), max_change_(max_change) {}

std::string AcceptanceTest::check(double setpoint, double control) const
{
    if (!(control >= params_.u_min && control <= params_.u_max)) return "opseg";
    if (!has_previous_) return "";

    const double d_gain = params_.Td / period_;
    const double allowance =
        std::fabs(params_.Kp) * ((1.0 + d_gain) * std::fabs(setpoint - setpoint_) +
                                 d_gain * std::fabs(setpoint_change_));
    if (!(std::fabs(control - control_) <= max_change_ + allowance)) return "promena";
    return "";
}

void AcceptanceTest::accept(double setpoint, double control)
{
    setpoint_change_ = has_previous_ ? setpoint - setpoint_ : 0.0;
    setpoint_ = setpoint;
    control_ = control;
    has_previous_ = true;
}

RecoveryBlock::RecoveryBlock(IController& primary, IController& alternate,
                             const AcceptanceTest& test, const EventLog& events)
    : primary_(primary), alternate_(alternate), test_(test), events_(events) {}

void RecoveryBlock::reset(double initial_error)
{
    primary_.reset(initial_error);
    alternate_.reset(initial_error);
    recovery_point_ = alternate_.state();
    test_.reset();
}

void RecoveryBlock::restore(const PidState& state)
{
    primary_.restore(state);
    recovery_point_ = state;
    test_.reset();
}

double RecoveryBlock::compute(double setpoint, double measurement)
{
    double control = primary_.compute(setpoint, measurement);
    const std::string reason = test_.check(setpoint, control);

    if (!reason.empty())
    {
        alternate_.set_state(recovery_point_);
        control = alternate_.compute(setpoint, measurement);
        const std::string alternate_reason = test_.check(setpoint, control);
        if (!alternate_reason.empty())
            throw SafeStop("recovery: oba algoritma odbijena (" + reason + "/" + alternate_reason + ")");
        primary_.set_state(alternate_.state());
        ++recoveries_;
        if (consecutive_++ == 0) events_.write("recovery", "alternate_used", reason);
    }
    else if (consecutive_ > 0)
    {
        events_.write("recovery", "primary_resumed", "posle=" + std::to_string(consecutive_));
        consecutive_ = 0;
    }

    test_.accept(setpoint, control);
    recovery_point_ = primary_.state();
    return control;
}

}
