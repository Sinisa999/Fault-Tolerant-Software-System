#pragma once

#include <string>

#include "motor.hpp"
#include "pid.hpp"

namespace ftpid 
{

struct Protections
{
    bool watchdog = false;
    bool checkpoint = false;
    bool crc = false;
    bool recovery = false;
    bool validation = false;

    static Protections parse(const std::string& text);
    std::string to_string() const;
};

struct ProtectionParams
{
    double watchdog_timeout = 0.2;
    double watchdog_startup = 5.0;
    double watchdog_max_restarts = 5;
    double checkpoint_interval = 50;
    double max_control_change = 5.0;
    double setpoint_min = -320.0;
    double setpoint_max = 320.0;
    double setpoint_max_jump = 250.0;
    double setpoint_confirm = 3;
    double sensor_max = 400.0;
    double sensor_hold = 5;
};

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

    Protections protections;
    ProtectionParams protection;
    std::string checkpoint_mode = "dynamic";
    bool resume = false;
    std::string fault = "none";

    void set(const std::string& key, const std::string& value);
    void load_file(const std::string& path);
    void validate() const;
    std::string to_string() const;
};

bool parse_command_line(int argc, const char* const* argv, Config& config);
std::string usage();

}
