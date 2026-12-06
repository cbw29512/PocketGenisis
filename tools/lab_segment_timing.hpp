#pragma once
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <ostream>

namespace genesis::lab::full_engine {
// Opt-in observer, no saved state or simulation decisions. Measure all ticks
// when enabled, so periodic phases cannot be missed by sampling. The timer
// overhead is included in the instrumented run, not a production benchmark.
struct SegmentTiming {
    using Clock=std::chrono::steady_clock;
    const bool enabled=std::getenv("PG_PROFILE_SEGMENTS")!=nullptr;
    std::uint64_t ticks{},engine_ns{},evidence_ns{},accounting_ns{};
    Clock::time_point mark{};
    void begin() noexcept {if(enabled)mark=Clock::now();}
    void lap(std::uint64_t& total) noexcept {
        if(!enabled)return;
        const auto now=Clock::now();
        total+=static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(now-mark).count());
        mark=now;
    }
    void engine() noexcept {lap(engine_ns);}
    void evidence() noexcept {lap(evidence_ns);}
    void accounting() noexcept {if(enabled){lap(accounting_ns);++ticks;}}
    void report(std::ostream& out,std::uint64_t seed,std::uint64_t end_tick) const {
        if(enabled)out<<"LAB_SEGMENT_TIMING seed="<<seed<<" end_tick="<<end_tick
                      <<" ticks="<<ticks<<" engine_ns="<<engine_ns
                      <<" evidence_ns="<<evidence_ns<<" accounting_ns="<<accounting_ns<<'\n';
    }
};
}
