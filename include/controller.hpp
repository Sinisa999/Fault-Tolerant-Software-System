#pragma once

#include <cstdint>
#include <vector>

#include "config.hpp"
#include "motor.hpp"
#include "pid.hpp"
#include "setpoint.hpp"

namespace ftpid 
{

struct SystemState 
{
    std::uint64_t iteration = 0;
    PidState pid;
    MotorState motor;
};

struct Sample 
{
    std::uint64_t iteration = 0;
    double time = 0.0;
    double setpoint = 0.0;
    double output = 0.0;
    double control = 0.0;
};

class LoopExtension 
{
public:
    virtual ~LoopExtension() = default;
    virtual void before_iteration(SystemState& ) {}
    virtual void on_inputs(double& , double& ) {}
    virtual void on_control(double& ) {}
    virtual void after_iteration(const SystemState& ) {}
};

class ControlLoop 
{
public:
    ControlLoop(const Config& config, IController& controller);

    void add_extension(LoopExtension& extension) { extensions_.push_back(&extension); }

    Sample step();
    bool finished() const { return iteration_ >= total_iterations_; }

    std::uint64_t total_iterations() const { return total_iterations_; }
    SystemState state() const;
    void set_state(const SystemState& state);
    void restore(const SystemState& state);

private:
    IController& controller_;
    Motor motor_;
    SetpointProfile setpoint_;
    double period_;
    double load_torque_;
    double load_time_;
    std::uint64_t iteration_ = 0;
    std::uint64_t total_iterations_;
    std::vector<LoopExtension*> extensions_;
};

}
