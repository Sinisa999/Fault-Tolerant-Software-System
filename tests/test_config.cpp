#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <vector>

#include "check.hpp"
#include "config.hpp"

using namespace ftpid;

static Config parse(std::vector<const char*> args) 
{
    args.insert(args.begin(), "ftpid");
    Config config;
    parse_command_line(static_cast<int>(args.size()), args.data(), config);
    return config;
}

int main() 
{
    const char* path = "test_config_tmp.cfg";
    std::ofstream(path) << "# komentar\nsetpoint = steps:0=1,2=3  # kraj linije\n\n"
                           "period=0.02\nomega0 = 7\n";

    const Config c = parse({"--config", path, "--period=0.005", "--realtime", "0"});
    CHECK(c.setpoint == "steps:0=1,2=3");
    CHECK_NEAR(c.period, 0.005, 0.0);
    CHECK_NEAR(c.initial.omega, 7.0, 0.0);
    CHECK(!c.realtime);

    std::ofstream(path) << c.to_string();
    Config reloaded;
    reloaded.load_file(path);
    CHECK(reloaded.to_string() == c.to_string());

    const char* help[] = {"ftpid", "--help"};
    CHECK(!parse_command_line(2, help, reloaded));

    CHECK_THROWS(parse({"--nepoznat", "1"}), std::invalid_argument);
    CHECK_THROWS(parse({"--period"}), std::invalid_argument);
    CHECK_THROWS(parse({"--period", "0"}), std::invalid_argument);
    CHECK_THROWS(parse({"--period", "nan"}), std::invalid_argument);
    CHECK_THROWS(parse({"--Kp", "1,5"}), std::invalid_argument);
    CHECK_THROWS(parse({"--u_min", "30"}), std::invalid_argument);
    CHECK(parse({"--protections", "all"}).protections.to_string() ==
          "watchdog,checkpoint,crc,recovery,validation");
    CHECK(parse({"--protections", "recovery,watchdog"}).protections.to_string() == "watchdog,recovery");
    CHECK_THROWS(parse({"--protections", "crc"}), std::invalid_argument);
    CHECK_THROWS(parse({"--protections", "nesto"}), std::invalid_argument);
    CHECK_THROWS(parse({"--checkpoint_interval", "2.5"}), std::invalid_argument);
    CHECK_THROWS(parse({"--fault", "hang"}), std::invalid_argument);
    CHECK_THROWS(parse({"--fault", "hang:-1"}), std::invalid_argument);
    CHECK_THROWS(parse({"--config", "ne_postoji.cfg"}), std::invalid_argument);

    std::ofstream(path) << "period 0.01\n";
    CHECK_THROWS(parse({"--config", path}), std::invalid_argument);
    std::remove(path);
    return report();
}
