#pragma once

#include <cstdint>
#include <functional>
#include <optional>
#include <string>

#include "controller.hpp"
#include "event_log.hpp"

namespace ftpid
{

class CheckpointStore
{
public:
    CheckpointStore(std::string path, bool use_crc, const EventLog& events);

    bool save(const SystemState& state);
    std::optional<SystemState> load() const;
    void clear() const;

private:
    std::optional<SystemState> load_file(const std::string& path) const;

    std::string path_;
    bool use_crc_;
    const EventLog& events_;
};

class CheckpointSchedule
{
public:
    CheckpointSchedule(CheckpointStore& store, std::uint64_t interval,
                       std::function<void()> before_save);

    void after_iteration(const SystemState& state);

private:
    CheckpointStore& store_;
    std::uint64_t interval_;
    std::function<void()> before_save_;
};

}
