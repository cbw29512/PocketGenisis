#pragma once
#include <cstddef>

// Host diagnostics only. No persisted state, gameplay inputs or RNG access.
namespace genesis::phase_profile {
enum class Phase : std::size_t {
    prelude, survival, disease, mortality, lifecycle, renewal,
    research_construction, economy, animal_ecology, finalization, count
};
}
#ifdef PG_LAB_PHASE_PROFILE
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <ostream>
#include <stdexcept>

namespace genesis::phase_profile {
class Timing;
inline thread_local Timing* active=nullptr;
class Timing {
    using Clock=std::chrono::steady_clock;
    static constexpr auto count=static_cast<std::size_t>(Phase::count);
    const bool enabled_=std::getenv("PG_PROFILE_PHASES")!=nullptr;
    std::array<std::uint64_t,count> totals_{};
    std::uint64_t ticks_{};
    std::size_t current_{};
    Clock::time_point last_{};
    bool ordered_=true;
    void lap() noexcept {
        const auto now=Clock::now();
        totals_[current_]+=static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(now-last_).count());
        last_=now;
    }
public:
    Timing()=default;
    Timing(const Timing&)=delete;
    Timing& operator=(const Timing&)=delete;
    ~Timing(){if(active==this)active=nullptr;}
    void begin() {
        if(!enabled_)return;
        if(active)throw std::runtime_error("nested engine phase timing");
        current_=0;ordered_=true;last_=Clock::now();active=this;
    }
    void transition(Phase next) noexcept {
        const auto n=static_cast<std::size_t>(next);
        if(n!=current_+1||n>=count){ordered_=false;return;}
        lap();current_=n;
    }
    void finish() {
        if(!enabled_)return;
        if(active!=this||!ordered_||current_!=count-1)
            throw std::runtime_error("incomplete engine phase timing");
        lap();active=nullptr;++ticks_;
    }
    void report(std::ostream& out,std::uint64_t seed,std::uint64_t end_tick) const {
        if(!enabled_)return;
        if(active==this)throw std::runtime_error("unfinished engine phase timing");
        constexpr std::array<const char*,count> names{{
            "prelude_ns","survival_ns","disease_ns","mortality_ns","lifecycle_ns",
            "renewal_ns","research_construction_ns","economy_ns","animal_ecology_ns",
            "finalization_ns"}};
        out<<"LAB_ENGINE_PHASES seed="<<seed<<" end_tick="<<end_tick<<" ticks="<<ticks_;
        for(std::size_t i=0;i<count;++i)out<<' '<<names[i]<<'='<<totals_[i];
        out<<'\n';
    }
};
inline void mark(Phase next) noexcept {if(active)active->transition(next);}
}
#else
namespace genesis::phase_profile {
inline constexpr void mark(Phase) noexcept {}
}
#endif
