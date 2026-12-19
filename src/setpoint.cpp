#include "setpoint.hpp"

#include <cmath>
#include <cstdlib>
#include <sstream>
#include <stdexcept>

namespace ftpid 
{

namespace 
{

constexpr double kPi = 3.14159265358979323846;

std::vector<std::string> split(const std::string& text, char separator) 
{
    std::vector<std::string> parts;
    std::stringstream stream(text);
    std::string part;
    while (std::getline(stream, part, separator)) parts.push_back(part);
    return parts;
}

std::vector<std::pair<double, double>> parse_points(const std::string& text) 
{
    std::vector<std::pair<double, double>> points;
    for (const auto& item : split(text, ',')) 
    {
        const auto eq = item.find('=');
        if (eq == std::string::npos)
            throw std::invalid_argument("setpoint: ocekivano vreme=vrednost, dobijeno '" + item + "'");
        const double time = parse_number(item.substr(0, eq));
        if (!std::isfinite(time) || (!points.empty() && time <= points.back().first))
            throw std::invalid_argument("setpoint: vremena moraju biti rastuca");
        points.emplace_back(time, parse_number(item.substr(eq + 1)));
    }
    if (points.empty()) throw std::invalid_argument("setpoint: nema nijedne tacke");
    return points;
}

}

double parse_number(const std::string& text) 
{
    char* end = nullptr;
    const double value = std::strtod(text.c_str(), &end);
    if (text.empty() || *end != '\0') throw std::invalid_argument("'" + text + "' nije broj");
    return value;
}

SetpointProfile SetpointProfile::parse(const std::string& text) 
{
    SetpointProfile profile;
    const auto colon = text.find(':');
    if (colon == std::string::npos) 
    {
        profile.value_ = parse_number(text);
        return profile;
    }

    const std::string kind = text.substr(0, colon);
    const std::string args = text.substr(colon + 1);
    if (kind == "steps" || kind == "ramp") 
    {
        profile.kind_ = kind == "steps" ? Kind::Steps : Kind::Ramp;
        profile.points_ = parse_points(args);
    } 
    else if (kind == "sine") 
    {
        const auto parts = split(args, ',');
        if (parts.size() != 3)
            throw std::invalid_argument("setpoint: sine trazi offset,amplituda,frekvencija");
        profile.kind_ = Kind::Sine;
        profile.value_ = parse_number(parts[0]);
        profile.amplitude_ = parse_number(parts[1]);
        profile.frequency_ = parse_number(parts[2]);
    } 
    else 
    {
        throw std::invalid_argument("setpoint: nepoznat oblik '" + kind + "'");
    }
    return profile;
}

double SetpointProfile::at(double time) const 
{
    constexpr double eps = 1e-9;

    if (kind_ == Kind::Constant) return value_;
    if (kind_ == Kind::Sine) return value_ + amplitude_ * std::sin(2.0 * kPi * frequency_ * time);

    if (time + eps < points_.front().first) return points_.front().second;
    std::size_t i = 0;
    while (i + 1 < points_.size() && points_[i + 1].first <= time + eps) ++i;
    if (kind_ == Kind::Steps || i + 1 == points_.size()) return points_[i].second;

    const auto& [t0, v0] = points_[i];
    const auto& [t1, v1] = points_[i + 1];
    return v0 + (v1 - v0) * (time - t0) / (t1 - t0);
}

}
