#pragma once
#include <cstdint>
namespace genesis::observer {
// Wall-clock measurement of the simulation step only, not whole-chip CPU.
// Presentation state only: never serialized or used by simulation decisions.
struct Diagnostics {
    bool rate_valid{},storage_valid{},save_valid{};
    double ticks_per_second{},step_busy_percent{};
    std::uint64_t free_heap{},free_psram{},minimum_heap{},stack_watermark{};
    std::uint64_t sd_free{},sd_total{},save_us{},uptime_us{},peak_step_us{};
};
class PerformanceWindow {
    std::uint64_t start_{},start_tick_{},busy_{},peak_{};
    bool armed_{};
public:
    void arm(std::uint64_t now,std::uint64_t tick) noexcept {
        start_=now;start_tick_=tick;busy_=peak_=0;armed_=true;
    }
    void step(std::uint64_t duration) noexcept {
        if(!armed_)return;
        busy_+=duration;if(duration>peak_)peak_=duration;
    }
    bool sample(std::uint64_t now,std::uint64_t tick,Diagnostics& out) noexcept {
        if(!armed_||now<start_||tick<start_tick_){
            arm(now,tick);out.rate_valid=false;return false;
        }
        const auto elapsed=now-start_;
        if(elapsed<5000000)return false;
        out.ticks_per_second=double(tick-start_tick_)*1000000.0/double(elapsed);
        // A window boundary or interrupted timing must not show >100%.
        out.step_busy_percent=100.0*double(busy_>elapsed?elapsed:busy_)/double(elapsed);
        out.peak_step_us=peak_;out.rate_valid=true;
        arm(now,tick);return true;
    }
};
inline void storage_sample(Diagnostics& d,std::uint64_t total,std::uint64_t used) noexcept {
    // Existing world occupies storage. A zero result may indicate FS failure.
    d.storage_valid=total>0&&used>0&&used<=total;
    d.sd_total=d.storage_valid?total:0;
    d.sd_free=d.storage_valid?total-used:0;
}
}
