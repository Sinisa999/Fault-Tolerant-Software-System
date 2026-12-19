#pragma once

namespace ftpid 
{

struct PidParams 
{
    double Kp = 0.5;
    double Ti = 0.5;
    double Td = 0.005;
    double u_min = -24.0;
    double u_max = 24.0;
};

struct PidState 
{
    double integral = 0.0;
    double prev_error = 0.0;
    double prev_error2 = 0.0;
    double last_control = 0.0;
};

class IController 
{
public:
    virtual ~IController() = default;
    virtual void reset(double initial_error) = 0;
    virtual double compute(double setpoint, double measurement) = 0;
    virtual PidState state() const = 0;
    virtual void set_state(const PidState& state) = 0;
    virtual void restore(const PidState& state) { set_state(state); }
};

class Pid : public IController 
{
public:
    Pid(const PidParams& params, double period);

    void reset(double initial_error) override;
    double compute(double setpoint, double measurement) override;
    PidState state() const override { return state_; }
    void set_state(const PidState& state) override { state_ = state; }

private:
    PidParams params_;
    double period_;
    PidState state_;
};

class IncrementalPid : public IController
{
public:
    IncrementalPid(const PidParams& params, double period);

    void reset(double initial_error) override;
    double compute(double setpoint, double measurement) override;
    PidState state() const override { return state_; }
    void set_state(const PidState& state) override { state_ = state; }

private:
    PidParams params_;
    double period_;
    PidState state_;
};

}
