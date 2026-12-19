#pragma once

#include <string>
#include <utility>
#include <vector>

namespace ftpid 
{

class SetpointProfile 
{
public:
    static SetpointProfile parse(const std::string& text);

    double at(double time) const;

private:
    enum class Kind { Constant, Steps, Ramp, Sine };
    Kind kind_ = Kind::Constant;
    double value_ = 0.0;
    double amplitude_ = 0.0;
    double frequency_ = 0.0;
    std::vector<std::pair<double, double>> points_;
};

double parse_number(const std::string& text);

}
