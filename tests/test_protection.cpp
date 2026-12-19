#include <functional>
#include <limits>
#include <string>
#include <vector>

#include "check.hpp"
#include "controller.hpp"
#include "protection/input_validation.hpp"
#include "protection/recovery_blocks.hpp"
#include "protection/safe_stop.hpp"

using namespace ftpid;

static const double kNaN = std::numeric_limits<double>::quiet_NaN();
static const double kInf = std::numeric_limits<double>::infinity();

struct FaultyPid : Pid
{
    using Pid::Pid;
    std::function<double(int, double)> corrupt;
    int calls = 0;
    double compute(double sp, double y) override { return corrupt(calls++, Pid::compute(sp, y)); }
};

struct Corruption : LoopExtension
{
    std::function<void(SystemState&)> state = [](SystemState&) {};
    std::function<void(int, double&, double&)> inputs = [](int, double&, double&) {};
    int iteration = 0;
    void before_iteration(SystemState& s) override
    {
        iteration = static_cast<int>(s.iteration);
        state(s);
    }
    void on_inputs(double& sp, double& y) override { inputs(iteration, sp, y); }
};

static double max_difference(const std::vector<Sample>& a, const std::vector<Sample>& b)
{
    double worst = a.size() == b.size() ? 0.0 : kInf;
    for (std::size_t i = 0; i < a.size() && i < b.size(); ++i)
        worst = std::max(worst, std::fabs(a[i].output - b[i].output));
    return worst;
}

static std::vector<Sample> run(ControlLoop& loop)
{
    std::vector<Sample> samples;
    while (!loop.finished()) samples.push_back(loop.step());
    return samples;
}

int main()
{
    const EventLog events("test_protection_tmp.events.csv");
    Config c;
    c.setpoint = "steps:0=50,2=120,4=-40,6=0";
    c.duration = 8;
    const double limit = c.protection.max_control_change;

    Pid reference_pid(c.pid, c.period);
    ControlLoop reference_loop(c, reference_pid);
    const auto reference = run(reference_loop);

    const auto with_recovery = [&](IController& primary, LoopExtension* extension,
                                   std::uint64_t& recoveries)
    {
        IncrementalPid alternate(c.pid, c.period);
        RecoveryBlock block(primary, alternate, AcceptanceTest(c.pid, c.period, limit), events);
        ControlLoop loop(c, block);
        if (extension) loop.add_extension(*extension);
        const auto samples = run(loop);
        recoveries = block.recoveries();
        return samples;
    };
    std::uint64_t recoveries = 0;

    {
        Pid primary(c.pid, c.period);
        CHECK(max_difference(with_recovery(primary, nullptr, recoveries), reference) == 0.0);
        CHECK(recoveries == 0);
    }
    for (const double bad : {30.0, -30.0, kNaN, kInf}) {
        FaultyPid primary(c.pid, c.period);
        primary.corrupt = [bad](int call, double u) { return call == 300 ? bad : u; };
        CHECK(max_difference(with_recovery(primary, nullptr, recoveries), reference) < 1e-6);
        CHECK(recoveries == 1);
    }
    {
        FaultyPid primary(c.pid, c.period);
        primary.corrupt = [](int call, double u) { return call == 150 ? u + 8.0 : u; };
        CHECK(max_difference(with_recovery(primary, nullptr, recoveries), reference) < 1e-6);
        CHECK(recoveries == 1);
    }
    {
        Pid primary(c.pid, c.period);
        Corruption corruption;
        corruption.state = [](SystemState& s) { if (s.iteration == 150) s.pid.integral = -1e6; };
        CHECK(max_difference(with_recovery(primary, &corruption, recoveries), reference) < 1e-6);
        CHECK(recoveries == 1);
    }
    {
        FaultyPid primary(c.pid, c.period);
        primary.corrupt = [](int, double) { return kNaN; };
        const auto samples = with_recovery(primary, nullptr, recoveries);
        CHECK(recoveries == samples.size());
        CHECK_NEAR(samples[199].output, 50.0, 2.0);
        CHECK_NEAR(samples[399].output, 120.0, 3.0);
        CHECK_NEAR(samples[599].output, -40.0, 3.0);
    }
    {
        Pid primary(c.pid, c.period);
        Corruption corruption;
        corruption.inputs = [](int i, double&, double& y) { if (i == 100) y = kNaN; };
        CHECK_THROWS(with_recovery(primary, &corruption, recoveries), SafeStop);
    }
    {
        const PidParams wide{0.5, 0.5, 0.005, -1e9, 1e9};
        Pid a(wide, 0.01);
        IncrementalPid b(wide, 0.01);
        a.reset(3.0);
        b.reset(3.0);
        for (int i = 0; i < 500; ++i)
        {
            const double y = 2.0 * std::sin(0.05 * i);
            CHECK_NEAR(b.compute(3.0, y), a.compute(3.0, y), 1e-9);
        }
        CHECK_NEAR(b.state().integral, a.state().integral, 1e-9);
    }

    const ProtectionParams p;
    const auto feed = [](InputValidation& v, double sp, double y)
    {
        v.on_inputs(sp, y);
        return std::pair<double, double>(sp, y);
    };
    {
        InputValidation v(p, events);
        CHECK(feed(v, kNaN, 0).first == 0.0);
        CHECK(feed(v, 100, 0).first == 100.0);
        CHECK(feed(v, kInf, 0).first == 100.0);
        CHECK(feed(v, 330, 0).first == 320.0);
        CHECK(feed(v, 100, 0).first == 100.0);
        CHECK(feed(v, -300, 0).first == 100.0);
        CHECK(feed(v, 100, 0).first == 100.0);
        CHECK(feed(v, -300, 0).first == 100.0);
        CHECK(feed(v, -300, 0).first == 100.0);
        CHECK(feed(v, -300, 0).first == -300.0);
        CHECK(feed(v, -300, 0).first == -300.0);
    }
    {
        InputValidation v(p, events);
        CHECK(feed(v, 0, 42).second == 42.0);
        for (const double bad : {kNaN, kInf, -kInf, 1e6, -401.0}) CHECK(feed(v, 0, bad).second == 42.0);
        CHECK_THROWS(feed(v, 0, kNaN), SafeStop);
        InputValidation fresh(p, events);
        CHECK_THROWS(feed(fresh, 0, kNaN), SafeStop);
    }
    {
        Corruption corruption;
        corruption.inputs = [](int i, double&, double& y) { if (i >= 300 && i < 304) y = kNaN; };
        for (const bool enabled : {true, false})
        {
            Pid pid(c.pid, c.period);
            ControlLoop loop(c, pid);
            InputValidation validation(p, events);
            loop.add_extension(corruption);
            if (enabled) loop.add_extension(validation);
            const auto samples = run(loop);
            if (enabled) CHECK(max_difference(samples, reference) < 0.5);
            else CHECK(std::isnan(samples.back().output));
        }
    }
    events.clear();
    return report();
}
