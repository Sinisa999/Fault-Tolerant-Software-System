#include "controller.hpp"

#include <cmath>

namespace ftpid {

ControlLoop::ControlLoop(const Config& config, IController& controller): 
      controller_(controller),
      motor_(config.motor, config.initial, config.plant_step),
      setpoint_(SetpointProfile::parse(config.setpoint)),
      period_(config.period),
      load_torque_(config.load_torque),
      load_time_(config.load_time),
      total_iterations_(static_cast<std::uint64_t>(std::llround(config.duration / config.period))) 
{
    const double initial_error = setpoint_.at(0.0) - motor_.omega();
    controller_.reset(std::isfinite(initial_error) ? initial_error : 0.0);
}

Sample ControlLoop::step() 
{
    if (!extensions_.empty()) 
    {
        SystemState current = state();
        for (auto* extension : extensions_) extension->before_iteration(current);
        set_state(current);
    }

    Sample sample;
    sample.iteration = iteration_;
    sample.time = static_cast<double>(iteration_) * period_;
    sample.output = motor_.omega();

    double setpoint = setpoint_.at(sample.time);
    double measurement = sample.output;
    for (auto* extension : extensions_) extension->on_inputs(setpoint, measurement);
    sample.setpoint = setpoint;

    double control = controller_.compute(setpoint, measurement);
    for (auto* extension : extensions_) extension->on_control(control);
    sample.control = control;

    const double load = sample.time + 1e-9 >= load_time_ ? load_torque_ : 0.0;
    motor_.step(control, load, period_);
    ++iteration_;

    for (auto* extension : extensions_) extension->after_iteration(state());
    return sample;
}

SystemState ControlLoop::state() const 
{
    return {iteration_, controller_.state(), motor_.state()};
}

void ControlLoop::set_state(const SystemState& state) 
{
    iteration_ = state.iteration;
    controller_.set_state(state.pid);
    motor_.set_state(state.motor);
}

void ControlLoop::restore(const SystemState& state)
{
    set_state(state);
    controller_.restore(state.pid);
}

}
