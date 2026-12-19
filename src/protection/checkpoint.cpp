#include "protection/checkpoint.hpp"

#include <cstdio>
#include <cstddef>
#include <cstring>
#include <filesystem>
#include <type_traits>

#include "protection/crc.hpp"

namespace ftpid
{

namespace
{

struct Record
{
    char magic[4];
    std::uint32_t version;
    std::uint64_t iteration;
    double integral, prev_error, prev_error2, last_control;
    double omega, current;
    std::uint32_t crc;
    std::uint32_t reserved;
};
static_assert(std::is_trivially_copyable_v<Record> && sizeof(Record) == 72);

constexpr char kMagic[4] = {'F', 'T', 'C', 'P'};
constexpr std::uint32_t kVersion = 1;

std::uint32_t record_crc(const Record& record) { return crc32(&record, offsetof(Record, crc)); }

}

CheckpointStore::CheckpointStore(std::string path, bool use_crc, const EventLog& events)
    : path_(std::move(path)), use_crc_(use_crc), events_(events) {}

bool CheckpointStore::save(const SystemState& state)
{
    Record record{};
    std::memcpy(record.magic, kMagic, sizeof kMagic);
    record.version = kVersion;
    record.iteration = state.iteration;
    record.integral = state.pid.integral;
    record.prev_error = state.pid.prev_error;
    record.prev_error2 = state.pid.prev_error2;
    record.last_control = state.pid.last_control;
    record.omega = state.motor.omega;
    record.current = state.motor.current;
    if (use_crc_) record.crc = record_crc(record);

    const std::string temporary = path_ + ".tmp";
    std::FILE* file = std::fopen(temporary.c_str(), "wb");
    bool ok = file != nullptr;
    if (file)
    {
        ok = std::fwrite(&record, sizeof record, 1, file) == 1;
        ok = std::fclose(file) == 0 && ok;
    }
    if (ok)
    {
        std::error_code error;
        if (std::filesystem::exists(path_, error))
            std::filesystem::rename(path_, path_ + ".prev", error);
        if (!error) std::filesystem::rename(temporary, path_, error);
        ok = !error;
    }
    if (!ok) events_.write("checkpoint", "save_failed");
    return ok;
}

std::optional<SystemState> CheckpointStore::load() const
{
    for (const auto& path : {path_, path_ + ".prev"})
        if (auto state = load_file(path)) return state;
    return std::nullopt;
}

std::optional<SystemState> CheckpointStore::load_file(const std::string& path) const
{
    std::FILE* file = std::fopen(path.c_str(), "rb");
    if (!file) return std::nullopt;
    Record record;
    const bool complete = std::fread(&record, sizeof record, 1, file) == 1;
    std::fclose(file);

    const std::string name = std::filesystem::path(path).filename().string();
    if (!complete || std::memcmp(record.magic, kMagic, sizeof kMagic) != 0 ||
        record.version != kVersion)
    {
        events_.write("checkpoint", "rejected_format", name);
        return std::nullopt;
    }
    if (use_crc_ && record.crc != record_crc(record))
    {
        events_.write("crc", "rejected_crc", name);
        return std::nullopt;
    }

    SystemState state;
    state.iteration = record.iteration;
    state.pid = {record.integral, record.prev_error, record.prev_error2, record.last_control};
    state.motor = {record.omega, record.current};
    return state;
}

void CheckpointStore::clear() const
{
    std::error_code ignored;
    for (const char* suffix : {"", ".prev", ".tmp"})
        std::filesystem::remove(path_ + suffix, ignored);
}

CheckpointSchedule::CheckpointSchedule(CheckpointStore& store, std::uint64_t interval,
                                       std::function<void()> before_save)
    : store_(store), interval_(interval), before_save_(std::move(before_save)) {}

void CheckpointSchedule::after_iteration(const SystemState& state)
{
    if (interval_ == 0 || state.iteration % interval_ != 0) return;
    before_save_();
    store_.save(state);
}

}
