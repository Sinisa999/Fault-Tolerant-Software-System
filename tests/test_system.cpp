#include <algorithm>
#include <string>
#include <vector>

#include "check.hpp"
#include "controller.hpp"

using namespace ftpid;

static std::vector<Sample> run(const Config& config) 
{
    Pid pid(config.pid, config.period);
    ControlLoop loop(config, pid);
    std::vector<Sample> samples;
    while (!loop.finished()) samples.push_back(loop.step());
    return samples;
}

static Config make(const std::string& setpoint, double duration) 
{
    Config config;
    config.setpoint = setpoint;
    config.duration = duration;
    return config;
}

static double max_error(const std::vector<Sample>& samples, double from, double to) 
{
    double worst = 0.0;
    for (const auto& s : samples)
        if (s.time >= from && s.time < to) worst = std::max(worst, std::fabs(s.setpoint - s.output));
    return worst;
}

static double max_output(const std::vector<Sample>& samples) 
{
    double best = samples.front().output;
    for (const auto& s : samples) best = std::max(best, s.output);
    return best;
}

int main() 
{
    {
        const auto s = run(make("100", 5));
        CHECK(s.size() == 500);
        CHECK(max_error(s, 2.5, 5) < 2.0);
        CHECK(max_error(s, 4.5, 5) < 0.1);
        CHECK(max_output(s) < 115.0);
        for (const auto& x : s) CHECK(x.control >= -24.0 && x.control <= 24.0);
    }
    {
        const auto s = run(make("steps:0=50,3=120,6=-40,10=0", 13));
        CHECK(max_error(s, 2.5, 3) < 1.0);
        CHECK(max_error(s, 5.5, 6) < 2.0);
        CHECK(max_error(s, 9.5, 10) < 2.0);
        CHECK(max_error(s, 12.5, 13) < 1.0);
    }
    {
        CHECK(max_error(run(make("ramp:0=0,3=150,5=150", 5)), 0, 5) < 10.0);
        CHECK(max_error(run(make("sine:60,20,0.5", 6)), 2, 6) < 12.0);
    }
    {
        Config c = make("100", 8);
        c.load_torque = 0.3;
        c.load_time = 4;
        const auto s = run(c);
        CHECK(max_error(s, 4, 5) > 1.0);
        CHECK(max_error(s, 7.5, 8) < 0.5);
    }
    {
        Config c = make("50", 5);
        c.initial = {150.0, 1.0};
        const auto s = run(c);
        CHECK_NEAR(s.front().output, 150.0, 0.0);
        CHECK(max_error(s, 4.5, 5) < 0.5);
    }
    {
        const auto s = run(make("steps:0=300,4=80", 8));
        CHECK(max_error(s, 7, 8) < 1.0);
    }
    {
        Config c = make("100", 5);
        c.period = 0.02;
        const auto s = run(c);
        CHECK(s.size() == 250);
        CHECK(max_error(s, 4.5, 5) < 0.5);
    }
    {
        const Config c = make("steps:0=50,1=120", 3);
        const auto reference = run(c);
        Pid pid_a(c.pid, c.period), pid_b(c.pid, c.period);
        ControlLoop first(c, pid_a), second(c, pid_b);
        for (int i = 0; i < 137; ++i) first.step();
        second.set_state(first.state());
        for (std::size_t i = 137; i < reference.size(); ++i) {
            const Sample x = second.step();
            CHECK(x.iteration == i);
            CHECK(x.output == reference[i].output && x.control == reference[i].control);
        }
        CHECK(second.finished());
    }
    {
        struct Override : LoopExtension {
            int after = 0;
            void on_control(double& u) override { u = 0.0; }
            void after_iteration(const SystemState&) override { ++after; }
        } override_control;
        LoopExtension neutral;
        const Config c = make("100", 1);
        const auto reference = run(c);

        Pid pid_a(c.pid, c.period), pid_b(c.pid, c.period);
        ControlLoop changed(c, pid_a), same(c, pid_b);
        changed.add_extension(override_control);
        same.add_extension(neutral);
        for (const auto& expected : reference) {
            CHECK(same.step().output == expected.output);
            CHECK(changed.step().output == 0.0);
        }
        CHECK(override_control.after == 100);
    }
    return report();
}
