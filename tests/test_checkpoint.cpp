#include <cstdio>
#include <string>

#include "check.hpp"
#include "protection/checkpoint.hpp"
#include "protection/crc.hpp"

using namespace ftpid;

static const std::string kPath = "test_checkpoint_tmp";

static SystemState make_state(std::uint64_t iteration)
{
    SystemState s;
    s.iteration = iteration;
    s.pid = {0.1 * iteration, -2.5, 1.0 / 3.0, 11.0};
    s.motor = {99.9, 0.7};
    return s;
}

static bool same(const SystemState& a, const SystemState& b)
{
    return a.iteration == b.iteration && a.pid.integral == b.pid.integral &&
           a.pid.prev_error == b.pid.prev_error && a.pid.prev_error2 == b.pid.prev_error2 &&
           a.pid.last_control == b.pid.last_control && a.motor.omega == b.motor.omega &&
           a.motor.current == b.motor.current;
}

static void flip_bit(const std::string& path, long offset, int bit)
{
    std::FILE* f = std::fopen(path.c_str(), "r+b");
    std::fseek(f, offset, SEEK_SET);
    const int byte = std::fgetc(f);
    std::fseek(f, offset, SEEK_SET);
    std::fputc(byte ^ (1 << bit), f);
    std::fclose(f);
}

int main()
{
    CHECK(crc32("123456789", 9) == 0xCBF43926u);
    CHECK(crc32("", 0) == 0u);

    const EventLog events(kPath + ".events.csv");
    CheckpointStore store(kPath, true, events);
    store.clear();
    CHECK(!store.load());

    CHECK(store.save(make_state(50)));
    CHECK(same(*store.load(), make_state(50)));
    CHECK(store.save(make_state(100)));
    CHECK(same(*store.load(), make_state(100)));

    for (long offset = 8; offset < 68; ++offset)
        for (int bit = 0; bit < 8; ++bit)
        {
            flip_bit(kPath, offset, bit);
            CHECK(store.load()->iteration == 50);
            flip_bit(kPath, offset, bit);
        }
    CHECK(store.load()->iteration == 100);

    flip_bit(kPath, 20, 3);
    const CheckpointStore unprotected(kPath, false, events);
    CHECK(unprotected.load()->iteration == 100);
    CHECK(!same(*unprotected.load(), make_state(100)));

    std::fclose(std::fopen(kPath.c_str(), "wb"));
    CHECK(store.load()->iteration == 50);
    flip_bit(kPath + ".prev", 30, 0);
    CHECK(!store.load());

    int flushes = 0;
    CheckpointSchedule dynamic(store, 10, [&flushes] { ++flushes; });
    for (int i = 1; i <= 35; ++i) dynamic.after_iteration(make_state(i));
    CHECK(flushes == 3);
    CHECK(store.load()->iteration == 30);
    CheckpointSchedule fixed(store, 0, [&flushes] { ++flushes; });
    for (int i = 36; i <= 60; ++i) fixed.after_iteration(make_state(i));
    CHECK(flushes == 3);
    CHECK(store.load()->iteration == 30);

    store.clear();
    events.clear();
    return report();
}
