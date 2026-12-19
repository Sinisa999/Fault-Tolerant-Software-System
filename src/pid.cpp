#include "pid.hpp"

namespace ftpid 
{

namespace
{

PidState initial_state(const PidParams& params, double initial_error)
{
    return {0.0, initial_error, initial_error, params.Kp * initial_error};
}

}

Pid::Pid(const PidParams& params, double period) : params_(params), period_(period) 
{

}

void Pid::reset(double initial_error) 
{
    state_ = initial_state(params_, initial_error);
}

double Pid::compute(double setpoint, double measurement) 
{
    const double error = setpoint - measurement;
    const double derivative = (error - state_.prev_error) / period_;
    const double integral = state_.integral + error * period_;

    const double integral_term = params_.Ti > 0.0 ? integral / params_.Ti : 0.0;
    double u = params_.Kp * (error + integral_term + params_.Td * derivative);

    bool integrate = true;
    if (u > params_.u_max) 
    {
        u = params_.u_max;
        integrate = error < 0.0;
    } 
    else if (u < params_.u_min) 
    {
        u = params_.u_min;
        integrate = error > 0.0;
    }

    if (integrate) state_.integral = integral;
    state_.prev_error2 = state_.prev_error;
    state_.prev_error = error;
    state_.last_control = u;
    return u;
}

IncrementalPid::IncrementalPid(const PidParams& params, double period)
    : params_(params), period_(period) {}

void IncrementalPid::reset(double initial_error)
{
    state_ = initial_state(params_, initial_error);
}

double IncrementalPid::compute(double setpoint, double measurement)
{
    const double error = setpoint - measurement;
    const double proportional = error - state_.prev_error;
    const double integral = params_.Ti > 0.0 ? error * period_ / params_.Ti : 0.0;
    const double derivative =
        params_.Td * (error - 2.0 * state_.prev_error + state_.prev_error2) / period_;
    double u = state_.last_control + params_.Kp * (proportional + integral + derivative);

    if (u > params_.u_max)
    {
        u = params_.u_max;
    }
    else if (u < params_.u_min)
    {
        u = params_.u_min;
    }
    else if (params_.Ti > 0.0 && params_.Kp != 0.0)
    {
        state_.integral = params_.Ti * (u / params_.Kp - error -
                                        params_.Td * (error - state_.prev_error) / period_);
    }

    state_.prev_error2 = state_.prev_error;
    state_.prev_error = error;
    state_.last_control = u;
    return u;
}

}
