#include "event_log.hpp"

#include <cstdio>
#include <filesystem>

namespace ftpid
{

void EventLog::write(const std::string& source, const std::string& event,
                     const std::string& detail) const
{
    std::FILE* file = std::fopen(path_.c_str(), "a");
    if (!file)
    {
        std::fprintf(stderr, "Dogadjaj nije upisan: %s/%s\n", source.c_str(), event.c_str());
        return;
    }
    std::fseek(file, 0, SEEK_END);
    if (std::ftell(file) == 0) std::fputs("iteration,source,event,detail\n", file);
    std::fprintf(file, "%lld,%s,%s,%s\n", static_cast<long long>(iteration_), source.c_str(),
                 event.c_str(), detail.c_str());
    std::fclose(file);
}

void EventLog::clear() const
{
    std::error_code ignored;
    std::filesystem::remove(path_, ignored);
}

}
