#include <stdexcept>

#include "check.hpp"
#include "setpoint.hpp"

using namespace ftpid;

int main() 
{
    CHECK_NEAR(SetpointProfile::parse("-12.5").at(3.0), -12.5, 0.0);

    const auto steps = SetpointProfile::parse("steps:0=50,2=120,4=-40");
    CHECK_NEAR(steps.at(0.0), 50.0, 0.0);
    CHECK_NEAR(steps.at(1.99), 50.0, 0.0);
    CHECK_NEAR(steps.at(200 * 0.01), 120.0, 0.0);
    CHECK_NEAR(steps.at(100.0), -40.0, 0.0);

    const auto ramp = SetpointProfile::parse("ramp:1=10,3=30");
    CHECK_NEAR(ramp.at(0.0), 10.0, 0.0);
    CHECK_NEAR(ramp.at(2.0), 20.0, 1e-9);
    CHECK_NEAR(ramp.at(9.0), 30.0, 0.0);

    const auto sine = SetpointProfile::parse("sine:60,20,0.5");
    CHECK_NEAR(sine.at(0.0), 60.0, 1e-9);
    CHECK_NEAR(sine.at(0.5), 80.0, 1e-9);

    for (const char* bad : {"", "abc", "12x", "steps:", "steps:1", "steps:2=1,1=5", "ramp:0=a",
                            "sine:1,2", "circle:1"})
        CHECK_THROWS(SetpointProfile::parse(bad), std::invalid_argument);
    return report();
}
