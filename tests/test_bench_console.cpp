#include "bench_console.hpp"
#include <cstdio>
#include <cstring>

using target::BenchConsole;
using target::BenchLineResult;
using target::BenchMode;
using target::BenchSettings;

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::printf("FAIL line %d: %s\n", __LINE__, #cond); ++failures; } } while (0)

static BenchLineResult send(BenchConsole& c, const char* line, bool busy = false)
{
    BenchLineResult result = BenchLineResult::None;
    for (const char* p = line; *p != '\0'; ++p) {
        const auto r = c.feed(*p, busy);
        if (r != BenchLineResult::None) { result = r; }
    }
    const auto end = c.feed('\n', busy);
    return end != BenchLineResult::None ? end : result;
}

int main()
{
    BenchSettings defaults{};
    defaults.duty_percent = 15U;
    BenchConsole c{defaults, 20U};

    CHECK(send(c, "START") == BenchLineResult::NotBench);
    CHECK(send(c, "STOP") == BenchLineResult::NotBench);
    CHECK(send(c, "STATUS") == BenchLineResult::NotBench);
    CHECK(send(c, "BOGUS") == BenchLineResult::NotBench);
    CHECK(send(c, "CONFIG") == BenchLineResult::Config);
    CHECK(c.feed('\r', false) == BenchLineResult::None); // empty line (CR then LF pair)

    CHECK(send(c, "SET DUTY 18") == BenchLineResult::Changed);
    CHECK(c.settings().duty_percent == 18U);
    CHECK(send(c, "SET DUTY 21") == BenchLineResult::Rejected); // above the build ceiling
    CHECK(send(c, "SET DUTY 0") == BenchLineResult::Rejected);
    CHECK(send(c, "SET DUTY 1x") == BenchLineResult::Rejected);
    CHECK(send(c, "SET DUTY") == BenchLineResult::Rejected);
    CHECK(send(c, "SET DUTY 123456") == BenchLineResult::Rejected);
    CHECK(c.settings().duty_percent == 18U);

    CHECK(send(c, "SET DIR REV") == BenchLineResult::Changed);
    CHECK(c.settings().reverse);
    CHECK(send(c, "SET DIR FWD") == BenchLineResult::Changed);
    CHECK(!c.settings().reverse);
    CHECK(send(c, "SET DIR SIDEWAYS") == BenchLineResult::Rejected);

    CHECK(send(c, "SET MODE SWEEP") == BenchLineResult::Changed);
    CHECK(c.settings().mode == BenchMode::Sweep);
    CHECK(send(c, "SET MODE HOLD3") == BenchLineResult::Changed);
    CHECK(c.settings().mode == BenchMode::Hold && c.settings().hold_index == 3U);
    CHECK(send(c, "SET MODE HOLD6") == BenchLineResult::Rejected);
    CHECK(send(c, "SET MODE HOLD") == BenchLineResult::Rejected);
    CHECK(send(c, "SET MODE RUN") == BenchLineResult::Changed);
    CHECK(c.settings().mode == BenchMode::Run);

    CHECK(send(c, "SET RUNMS 20000") == BenchLineResult::Changed);
    CHECK(c.settings().max_run_ms == 20000U);
    CHECK(send(c, "SET RUNMS 99") == BenchLineResult::Rejected);
    CHECK(send(c, "SET RUNMS 60001") == BenchLineResult::Rejected);
    CHECK(send(c, "SET STALEMS 1000") == BenchLineResult::Changed);
    CHECK(send(c, "SET STALEMS 49") == BenchLineResult::Rejected);
    CHECK(send(c, "SET STEPMS 1000") == BenchLineResult::Changed);
    CHECK(send(c, "SET STEPMS 5001") == BenchLineResult::Rejected);
    CHECK(send(c, "SET NOPE 1") == BenchLineResult::Rejected);

    // Nothing may change while the motor is active, but CONFIG still works.
    const auto before = c.settings().duty_percent;
    CHECK(send(c, "SET DUTY 5", true) == BenchLineResult::Busy);
    CHECK(send(c, "DEFAULTS", true) == BenchLineResult::Busy);
    CHECK(c.settings().duty_percent == before);
    CHECK(send(c, "CONFIG", true) == BenchLineResult::Config);

    CHECK(send(c, "DEFAULTS") == BenchLineResult::Defaults);
    CHECK(c.settings().duty_percent == 15U && c.settings().mode == BenchMode::Run);

    // Garbage, overlong and discarded lines never change anything.
    CHECK(send(c, "SET DUTY 5\x01") == BenchLineResult::NotBench);
    CHECK(send(c, "SET MODE RUNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNN") == BenchLineResult::NotBench);
    c.feed('S', false); c.feed('E', false); c.discard_line();
    CHECK(c.feed('\n', false) == BenchLineResult::NotBench);
    CHECK(c.settings().duty_percent == 15U);

    if (failures == 0) { std::printf("bench_console_tests passed\n"); }
    return failures == 0 ? 0 : 1;
}
