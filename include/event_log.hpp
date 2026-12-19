#pragma once

#include <cstdint>
#include <string>

namespace ftpid
{

class EventLog
{
public:
    explicit EventLog(std::string path) : path_(std::move(path)) {}

    void set_iteration(std::int64_t iteration) const { iteration_ = iteration; }
    void write(const std::string& source, const std::string& event,
               const std::string& detail = "") const;
    void clear() const;

private:
    std::string path_;
    mutable std::int64_t iteration_ = -1;
};

}
