#pragma once

#include <string>

#include "config.hpp"
#include "controller.hpp"
#include "event_log.hpp"

namespace ftpid
{

class InputValidation : public LoopExtension
{
public:
    InputValidation(const ProtectionParams& params, const EventLog& events);

    void on_inputs(double& setpoint, double& measurement) override;

private:
    void check_setpoint(double& setpoint);
    void check_measurement(double& measurement);

    ProtectionParams params_;
    const EventLog& events_;
    bool has_setpoint_ = false;
    double setpoint_ = 0.0;
    std::string setpoint_status_;
    int jump_count_ = 0;
    bool has_measurement_ = false;
    double measurement_ = 0.0;
    int held_count_ = 0;
};

}
