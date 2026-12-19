#pragma once

namespace ftpid 
{

struct MotorParams 
{
    double J = 0.01;
    double b = 0.001;
    double K = 0.1;
    double R = 1.0;
    double L = 0.01;
};

struct MotorState 
{
    double omega = 0.0;
    double current = 0.0;
};

class Motor 
{
public:
    Motor(const MotorParams& params, const MotorState& initial, double max_step);

    void step(double voltage, double load_torque, double duration);

    double omega() const { return state_.omega; }
    const MotorState& state() const { return state_; }
    void set_state(const MotorState& state) { state_ = state; }

private:
    MotorParams params_;
    MotorState state_;
    double max_step_;
};

}
