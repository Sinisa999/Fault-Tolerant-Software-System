#include "protection/input_validation.hpp"

#include <algorithm>
#include <cmath>

#include "protection/safe_stop.hpp"

namespace ftpid
{

InputValidation::InputValidation(const ProtectionParams& params, const EventLog& events)
    : params_(params), events_(events) {}

void InputValidation::on_inputs(double& setpoint, double& measurement)
{
    check_setpoint(setpoint);
    check_measurement(measurement);
}

void InputValidation::check_setpoint(double& setpoint)
{
    std::string status;
    if (!std::isfinite(setpoint))
    {
        status = "setpoint_invalid";
        setpoint = setpoint_;
    }
    else if (setpoint < params_.setpoint_min || setpoint > params_.setpoint_max)
    {
        status = "setpoint_out_of_range";
        setpoint = std::clamp(setpoint, params_.setpoint_min, params_.setpoint_max);
    }

    if (has_setpoint_ && std::fabs(setpoint - setpoint_) > params_.setpoint_max_jump)
    {
        if (++jump_count_ < params_.setpoint_confirm)
        {
            status = "setpoint_jump_held";
            setpoint = setpoint_;
        }
        else
        {
            status = "setpoint_jump_accepted";
            jump_count_ = 0;
        }
    }
    else
    {
        jump_count_ = 0;
    }

    if (!status.empty() && status != setpoint_status_) events_.write("validation", status);
    setpoint_status_ = status;
    setpoint_ = setpoint;
    has_setpoint_ = true;
}

void InputValidation::check_measurement(double& measurement)
{
    if (std::fabs(measurement) <= params_.sensor_max)
    {
        measurement_ = measurement;
        has_measurement_ = true;
        held_count_ = 0;
        return;
    }
    if (!has_measurement_ || held_count_ >= params_.sensor_hold)
        throw SafeStop("validation: nema ispravnog ocitavanja senzora");
    if (held_count_++ == 0) events_.write("validation", "sensor_held");
    measurement = measurement_;
}

}
