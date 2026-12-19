#include "config.hpp"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <functional>
#include <sstream>
#include <stdexcept>
#include <vector>

#include "setpoint.hpp"
#include "test_fault.hpp"

namespace ftpid 
{

namespace 
{

struct NumberKey 
{
    const char* name;
    std::function<double&(Config&)> ref;
};

const std::vector<NumberKey>& number_keys() 
{
    static const std::vector<NumberKey> keys = 
    {
        {"period", [](Config& c) -> double& { return c.period; }},
        {"duration", [](Config& c) -> double& { return c.duration; }},
        {"plant_step", [](Config& c) -> double& { return c.plant_step; }},
        {"omega0", [](Config& c) -> double& { return c.initial.omega; }},
        {"current0", [](Config& c) -> double& { return c.initial.current; }},
        {"load_torque", [](Config& c) -> double& { return c.load_torque; }},
        {"load_time", [](Config& c) -> double& { return c.load_time; }},
        {"J", [](Config& c) -> double& { return c.motor.J; }},
        {"b", [](Config& c) -> double& { return c.motor.b; }},
        {"K", [](Config& c) -> double& { return c.motor.K; }},
        {"R", [](Config& c) -> double& { return c.motor.R; }},
        {"L", [](Config& c) -> double& { return c.motor.L; }},
        {"Kp", [](Config& c) -> double& { return c.pid.Kp; }},
        {"Ti", [](Config& c) -> double& { return c.pid.Ti; }},
        {"Td", [](Config& c) -> double& { return c.pid.Td; }},
        {"u_min", [](Config& c) -> double& { return c.pid.u_min; }},
        {"u_max", [](Config& c) -> double& { return c.pid.u_max; }},
        {"watchdog_timeout", [](Config& c) -> double& { return c.protection.watchdog_timeout; }},
        {"watchdog_startup", [](Config& c) -> double& { return c.protection.watchdog_startup; }},
        {"watchdog_max_restarts", [](Config& c) -> double& { return c.protection.watchdog_max_restarts; }},
        {"checkpoint_interval", [](Config& c) -> double& { return c.protection.checkpoint_interval; }},
        {"max_control_change", [](Config& c) -> double& { return c.protection.max_control_change; }},
        {"setpoint_min", [](Config& c) -> double& { return c.protection.setpoint_min; }},
        {"setpoint_max", [](Config& c) -> double& { return c.protection.setpoint_max; }},
        {"setpoint_max_jump", [](Config& c) -> double& { return c.protection.setpoint_max_jump; }},
        {"setpoint_confirm", [](Config& c) -> double& { return c.protection.setpoint_confirm; }},
        {"sensor_max", [](Config& c) -> double& { return c.protection.sensor_max; }},
        {"sensor_hold", [](Config& c) -> double& { return c.protection.sensor_hold; }},
    };
    return keys;
}

std::string trim(const std::string& text) 
{
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    return text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
}

void require(bool condition, const std::string& message) 
{
    if (!condition) throw std::invalid_argument(message);
}

}

Protections Protections::parse(const std::string& text)
{
    Protections result;
    if (text == "none") return result;
    if (text == "all") return {true, true, true, true, true};
    std::stringstream stream(text);
    std::string name;
    require(!text.empty(), "protections: prazna lista");
    while (std::getline(stream, name, ','))
    {
        name = trim(name);
        if (name == "watchdog") result.watchdog = true;
        else if (name == "checkpoint") result.checkpoint = true;
        else if (name == "crc") result.crc = true;
        else if (name == "recovery") result.recovery = true;
        else if (name == "validation") result.validation = true;
        else throw std::invalid_argument("protections: nepoznata zastita '" + name + "'");
    }
    return result;
}

std::string Protections::to_string() const
{
    std::string text;
    const auto add = [&text](bool enabled, const char* name)
    {
        if (enabled) text += (text.empty() ? "" : ",") + std::string(name);
    };
    add(watchdog, "watchdog");
    add(checkpoint, "checkpoint");
    add(crc, "crc");
    add(recovery, "recovery");
    add(validation, "validation");
    return text.empty() ? "none" : text;
}

void Config::set(const std::string& key, const std::string& value) 
{
    for (const auto& item : number_keys()) 
    {
        if (key == item.name) 
        {
            try 
            {
                item.ref(*this) = parse_number(value);
            } catch (const std::invalid_argument& error) 
            {
                throw std::invalid_argument(key + ": " + error.what());
            }
            return;
        }
    }
    if (key == "setpoint") 
    {
        SetpointProfile::parse(value);
        setpoint = value;
    } else if (key == "realtime") 
    {
        require(value == "0" || value == "1", "realtime: dozvoljeno je 0 ili 1");
        realtime = value == "1";
    } else if (key == "log") 
    {
        log = value;
    } else if (key == "protections")
    {
        protections = Protections::parse(value);
    } else if (key == "checkpoint_mode")
    {
        require(value == "static" || value == "dynamic", "checkpoint_mode: static ili dynamic");
        checkpoint_mode = value;
    } else if (key == "resume")
    {
        require(value == "0" || value == "1", "resume: dozvoljeno je 0 ili 1");
        resume = value == "1";
    } else if (key == "fault")
    {
        TestFault(value, 0.0);
        fault = value;
    } else 
    {
        throw std::invalid_argument("nepoznat parametar '" + key + "'");
    }
}

void Config::load_file(const std::string& path) 
{
    std::ifstream file(path);
    require(file.is_open(), "ne mogu da otvorim konfiguraciju '" + path + "'");
    std::string line;
    for (int number = 1; std::getline(file, line); ++number) 
    {
        line = trim(line.substr(0, line.find('#')));
        if (line.empty()) continue;
        const std::string where = path + ":" + std::to_string(number) + ": ";
        const auto eq = line.find('=');
        require(eq != std::string::npos, where + "ocekivano kljuc = vrednost");
        try 
        {
            set(trim(line.substr(0, eq)), trim(line.substr(eq + 1)));
        } 
        catch (const std::invalid_argument& error) 
        {
            throw std::invalid_argument(where + error.what());
        }
    }
}

void Config::validate() const 
{
    Config copy = *this;
    for (const auto& item : number_keys())
        require(std::isfinite(item.ref(copy)), std::string(item.name) + " mora biti konacan broj");
    require(period > 0.0, "period mora biti > 0");
    require(duration >= period, "duration mora biti >= period");
    require(plant_step > 0.0, "plant_step mora biti > 0");
    require(motor.J > 0.0 && motor.L > 0.0, "J i L moraju biti > 0");
    require(pid.Ti >= 0.0 && pid.Td >= 0.0, "Ti i Td moraju biti >= 0");
    require(pid.u_min < pid.u_max, "u_min mora biti manje od u_max");

    const ProtectionParams& p = protection;
    require(!protections.crc || protections.checkpoint, "crc zahteva i checkpoint");
    require(p.watchdog_timeout >= 0.001 && p.watchdog_startup >= 0.001,
            "rokovi watchdog-a moraju biti >= 0.001");
    require(!protections.watchdog || !realtime || p.watchdog_timeout > period,
            "watchdog_timeout mora biti veci od perioda");
    require(p.watchdog_max_restarts >= 0.0, "watchdog_max_restarts mora biti >= 0");
    require(p.checkpoint_interval >= 1.0 && std::floor(p.checkpoint_interval) == p.checkpoint_interval,
            "checkpoint_interval mora biti ceo broj >= 1");
    require(p.max_control_change > 0.0, "max_control_change mora biti > 0");
    require(p.setpoint_min < p.setpoint_max, "setpoint_min mora biti manje od setpoint_max");
    require(p.setpoint_max_jump > 0.0 && p.setpoint_confirm >= 1.0 && p.sensor_max > 0.0 &&
                p.sensor_hold >= 0.0,
            "neispravna granica za proveru ulaza");
}

std::string Config::to_string() const 
{
    std::ostringstream out;
    out << "setpoint = " << setpoint << '\n';
    Config copy = *this;
    for (const auto& item : number_keys()) 
    {
        char buffer[64];
        std::snprintf(buffer, sizeof buffer, "%.17g", item.ref(copy));
        out << item.name << " = " << buffer << '\n';
    }
    out << "realtime = " << (realtime ? 1 : 0) << '\n'
        << "log = " << log << '\n'
        << "protections = " << protections.to_string() << '\n'
        << "checkpoint_mode = " << checkpoint_mode << '\n'
        << "fault = " << fault << '\n';
    return out.str();
}

bool parse_command_line(int argc, const char* const* argv, Config& config) 
{
    for (int i = 1; i < argc; ++i) 
    {
        std::string key = argv[i];
        if (key == "--help" || key == "-h") return false;
        require(key.rfind("--", 0) == 0, "neocekivan argument '" + key + "'");
        key = key.substr(2);

        std::string value;
        const auto eq = key.find('=');
        if (eq != std::string::npos) 
        {
            value = key.substr(eq + 1);
            key = key.substr(0, eq);
        } 
        else 
        {
            require(i + 1 < argc, "nedostaje vrednost za --" + key);
            value = argv[++i];
        }

        if (key == "config")
            config.load_file(value);
        else
            config.set(key, value);
    }
    config.validate();
    return true;
}

std::string usage() 
{
    return "Upotreba: ftpid [--config datoteka] [--kljuc vrednost | --kljuc=vrednost] ...\n\n"
           "Kljucevi i podrazumevane vrednosti:\n" +
           Config{}.to_string() +
           "resume = 0\n"
           "\nZastite: none, all ili lista: watchdog,checkpoint,crc,recovery,validation\n"
           "Otkazi za proveru: none, hang:K, overrun:K, crash:K (K = iteracija)\n"
           "\nOblici za setpoint:\n"
           "  100                      konstanta\n"
           "  steps:0=50,2=120         skokovi (vreme=vrednost)\n"
           "  ramp:0=0,3=150           linearna promena izmedju tacaka\n"
           "  sine:60,20,0.5           offset,amplituda,frekvencija [Hz]\n";
}

}
