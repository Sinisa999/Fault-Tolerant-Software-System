#pragma once

#include <string>

#include "motor.hpp"
#include "pid.hpp"

namespace ftpid 
{

struct Config 
{
    std::string setpoint = "100";
    double period = 0.01;
    double duration = 5.0;
    double plant_step = 1e-4;
    bool realtime = true;
    MotorState initial;
    double load_torque = 0.0;
    double load_time = 0.0;
    MotorParams motor;
    PidParams pid;
    std::string log = "results/run.csv";

    std::string protections = "none";
    std::string fault = "none";

    void set(const std::string& key, const std::string& value);
    void load_file(const std::string& path);
    void validate() const;
    std::string to_string() const;
};

bool parse_command_line(int argc, const char* const* argv, Config& config);
std::string usage();

}
