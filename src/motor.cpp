#include "motor.hpp"

#include <algorithm>
#include <cmath>

namespace ftpid 
{

Motor::Motor(const MotorParams& params, const MotorState& initial, double max_step) : params_(params), state_(initial), max_step_(max_step) 
{

}

void Motor::step(double voltage, double load_torque, double duration) 
{
    const long substeps = std::max(1L, static_cast<long>(std::ceil(duration / max_step_ - 1e-9)));
    const double h = duration / static_cast<double>(substeps);

    for (long n = 0; n < substeps; ++n) 
    {
        const double domega =
            (params_.K * state_.current - params_.b * state_.omega - load_torque) / params_.J;
        const double dcurrent = (voltage - params_.R * state_.current - params_.K * state_.omega) / params_.L;
        state_.omega += h * domega;
        state_.current += h * dcurrent;
    }
}

}
