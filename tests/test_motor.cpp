#include "check.hpp"
#include "motor.hpp"

using namespace ftpid;

int main() 
{
    const MotorParams p;
    const double denominator = p.b * p.R + p.K * p.K;

    Motor motor(p, {}, 1e-4);
    motor.step(12.0, 0.0, 15.0);
    CHECK_NEAR(motor.state().omega, p.K * 12.0 / denominator, 1e-3);
    CHECK_NEAR(motor.state().current, p.b * 12.0 / denominator, 1e-3);

    motor.step(12.0, 0.2, 15.0);
    CHECK_NEAR(motor.omega(), (p.K * 12.0 - p.R * 0.2) / denominator, 1e-3);

    Motor spinning(p, {100.0, 0.0}, 1e-4);
    spinning.step(0.0, 0.0, 15.0);
    CHECK_NEAR(spinning.omega(), 0.0, 1e-3);

    const double a = (p.R / p.L + p.b / p.J) / 2.0;
    const double w2 = denominator / (p.J * p.L);
    const double d = std::sqrt(a * a - w2);
    const double s1 = -a + d, s2 = -a - d;
    const double t = 0.5;
    const double exact = p.K * 12.0 / denominator *
                         (1.0 + (s2 * std::exp(s1 * t) - s1 * std::exp(s2 * t)) / (s1 - s2));
    Motor transient(p, {}, 1e-4);
    transient.step(12.0, 0.0, t);
    CHECK_NEAR(transient.omega(), exact, 0.05);
    return report();
}
