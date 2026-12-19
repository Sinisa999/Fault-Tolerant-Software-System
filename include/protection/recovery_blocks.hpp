#pragma once

#include <cstdint>
#include <string>

#include "event_log.hpp"
#include "pid.hpp"

namespace ftpid
{

class AcceptanceTest
{
public:
    AcceptanceTest(const PidParams& params, double period, double max_change);

    std::string check(double setpoint, double control) const;
    void accept(double setpoint, double control);
    void reset() { has_previous_ = false; }

private:
    PidParams params_;
    double period_;
    double max_change_;
    bool has_previous_ = false;
    double control_ = 0.0;
    double setpoint_ = 0.0;
    double setpoint_change_ = 0.0;
};

class RecoveryBlock : public IController
{
public:
    RecoveryBlock(IController& primary, IController& alternate, const AcceptanceTest& test,
                  const EventLog& events);

    void reset(double initial_error) override;
    double compute(double setpoint, double measurement) override;
    PidState state() const override { return primary_.state(); }
    void set_state(const PidState& state) override { primary_.set_state(state); }
    void restore(const PidState& state) override;

    std::uint64_t recoveries() const { return recoveries_; }

private:
    IController& primary_;
    IController& alternate_;
    AcceptanceTest test_;
    const EventLog& events_;
    PidState recovery_point_;
    std::uint64_t recoveries_ = 0;
    std::uint64_t consecutive_ = 0;
};

}
