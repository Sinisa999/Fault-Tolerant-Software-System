#include "pid.hpp"

namespace ftpid 
{

Pid::Pid(const PidParams& params, double period) : params_(params), period_(period) 
{

}

void Pid::reset(double initial_error) 
{
    state_.integral = 0.0;
    state_.prev_error = initial_error;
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
    state_.prev_error = error;
    return u;
}

}
