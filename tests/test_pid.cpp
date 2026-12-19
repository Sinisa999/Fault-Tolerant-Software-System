#include "check.hpp"
#include "pid.hpp"

using namespace ftpid;

int main() 
{
    const double T = 0.1;

    {
        Pid pid({2.0, 0.0, 0.0, -100, 100}, T);
        pid.reset(0.0);
        CHECK_NEAR(pid.compute(5.0, 2.0), 6.0, 1e-12);
    }
    {
        Pid pid({2.0, 0.5, 0.0, -100, 100}, T);
        pid.reset(0.0);
        CHECK_NEAR(pid.compute(1.0, 0.0), 2.0 * (1.0 + 0.1 / 0.5), 1e-12);
        CHECK_NEAR(pid.compute(1.0, 0.0), 2.0 * (1.0 + 0.2 / 0.5), 1e-12);
    }
    {
        Pid pid({2.0, 0.0, 0.05, -100, 100}, T);
        pid.reset(1.0);
        CHECK_NEAR(pid.compute(1.0, 0.0), 2.0, 1e-12);
        CHECK_NEAR(pid.compute(3.0, 0.0), 2.0 * (3.0 + 0.05 * 2.0 / T), 1e-12);
    }
    {
        Pid pid({1.0, 1.0, 0.0, -10, 10}, T);
        pid.reset(0.0);
        for (int i = 0; i < 100; ++i) CHECK_NEAR(pid.compute(50.0, 0.0), 10.0, 0.0);
        CHECK_NEAR(pid.state().integral, 0.0, 0.0);
        for (int i = 0; i < 100; ++i) CHECK_NEAR(pid.compute(-50.0, 0.0), -10.0, 0.0);
        CHECK_NEAR(pid.state().integral, 0.0, 0.0);
    }
    {
        Pid pid({1.0, 1.0, 0.0, -10, 10}, T);
        pid.set_state({20.0, 0.0});
        CHECK_NEAR(pid.compute(-1.0, 0.0), 10.0, 0.0);
        CHECK_NEAR(pid.state().integral, 19.9, 1e-12);
    }
    {
        Pid a({0.5, 0.5, 0.005, -24, 24}, T), b({0.5, 0.5, 0.005, -24, 24}, T);
        a.reset(0.0);
        for (int i = 0; i < 5; ++i) a.compute(10.0, i);
        b.set_state(a.state());
        CHECK(a.compute(10.0, 6.0) == b.compute(10.0, 6.0));
    }
    return report();
}
