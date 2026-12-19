#include <cstdio>
#include <exception>
#include <memory>
#include <stdexcept>

#include "config.hpp"
#include "controller.hpp"
#include "csv_logger.hpp"
#include "periodic_timer.hpp"
#include "pid.hpp"

int main(int argc, char** argv) 
{
    using namespace ftpid;

    Config config;
    try 
    {
        if (!parse_command_line(argc, argv, config)) 
        {
            std::fputs(usage().c_str(), stdout);
            return 0;
        }
    } 
    catch (const std::invalid_argument& error) 
    {
        std::fprintf(stderr, "Neispravni parametri: %s\n", error.what());
        return 2;
    }

    try 
    {
        Pid pid(config.pid, config.period);
        ControlLoop loop(config, pid);
        CsvLogger logger(config.log);
        write_text_file(config.log + ".cfg", config.to_string());

        std::unique_ptr<PeriodicTimer> timer;
        if (config.realtime) timer = std::make_unique<PeriodicTimer>(config.period);

        Sample last;
        while (!loop.finished()) 
        {
            last = loop.step();
            logger.write(last);
            if (timer) timer->wait_next();
        }
        logger.close();

        std::printf("Iteracija: %llu, poslednji setpoint: %.3f rad/s, izlaz: %.3f rad/s\n", static_cast<unsigned long long>(loop.total_iterations()), last.setpoint, last.output);
        if (timer)
            std::printf("Prekoracenja perioda: %llu, najvece kasnjenje: %.3f ms\n",static_cast<unsigned long long>(timer->overruns()), timer->max_lateness() * 1e3);
        std::printf("Log: %s\n", config.log.c_str());
    } 
    catch (const std::exception& error) 
    {
        std::fprintf(stderr, "Greska: %s\n", error.what());
        return 1;
    }
    return 0;
}
