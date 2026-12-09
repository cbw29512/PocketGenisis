#pragma once
#include "rng.hpp"
#include "probability.hpp"
#include "annual_research.hpp"

namespace genesis::production_trial {
// Shared deterministic manufacturing trial. The owner supplies the
// eligible noncertain threshold, not a recipe or a default success rate.
inline constexpr unsigned version=3;
inline constexpr std::uint64_t domain=UINT64_C(0x50524f4454524931);
inline constexpr std::uint64_t loss_domain=UINT64_C(0x50524f444c4f5331);
struct Record {
    std::uint64_t tick{},actor{},organization{};
    std::uint16_t winning_faces{},roll{};
    std::uint8_t loss_roll{}; // 0 on success; actual D10 face 1..10 on failure
};
struct Totals {
    std::uint64_t attempts{},successes{},effective_ppm{};
    std::array<std::uint64_t,10> failures_by_face{};
};
inline bool valid(const Totals& t) noexcept {
    constexpr auto cap=annual_research::ppm_per_success-1000;
    if(t.successes>t.attempts)return false;
    auto remaining=t.attempts-t.successes;
    for(auto count:t.failures_by_face){
        if(count>remaining)return false;
        remaining-=count;
    }
    return !remaining&&
        t.effective_ppm%1000==0&&t.attempts<=t.effective_ppm/1000&&
        (t.effective_ppm/cap<t.attempts||
         (t.effective_ppm/cap==t.attempts&&t.effective_ppm%cap==0));
}
inline bool valid(const Record& r,std::uint64_t tick,std::uint64_t next_id) noexcept {
    if(!r.tick)return !r.actor&&!r.organization&&!r.winning_faces&&!r.roll&&!r.loss_roll;
    return r.tick<=tick&&r.actor>=3&&r.actor<next_id&&r.organization&&
        r.organization<=r.tick&&r.winning_faces&&r.winning_faces<probability::faces&&
        r.roll<probability::faces&&
        (probability::succeeds(r.roll,r.winning_faces)?r.loss_roll==0:
            r.loss_roll>=1&&r.loss_roll<=10);
}
inline unsigned draw(std::uint64_t seed,std::uint64_t tick,std::uint64_t actor,
                     std::uint64_t organization) noexcept {
    Rng root{seed^domain};Rng date{root.next()^tick};
    Rng person{date.next()^actor};Rng local{person.next()^organization};
    std::uint32_t roll{};local.bounded(probability::faces,roll);return roll;
}
inline unsigned draw_loss(std::uint64_t seed,std::uint64_t tick,
        std::uint64_t actor,std::uint64_t organization) noexcept {
    Rng root{seed^loss_domain};Rng date{root.next()^tick};
    Rng person{date.next()^actor};Rng local{person.next()^organization};
    std::uint32_t roll{};local.bounded(10,roll);return roll+1;
}
inline bool replay(const Record& r,std::uint64_t seed) noexcept {
    return !r.tick||(r.roll==draw(seed,r.tick,r.actor,r.organization)&&
        r.loss_roll==(probability::succeeds(r.roll,r.winning_faces)?0:
            draw_loss(seed,r.tick,r.actor,r.organization)));
}
// The policy owner supplies ten nondecreasing loss percentages in tenths.
// No empirical probability or loss schedule is silently selected.
using LossTable=std::array<std::uint8_t,10>;
inline bool valid(const LossTable& t) noexcept {
    if(t.front()!=0||t.back()!=10)return false;
    for(unsigned i=1;i<t.size();++i)if(t[i]<t[i-1]||t[i]>10)return false;
    return true;
}
inline unsigned lost(unsigned units,unsigned tenths) noexcept {
    // Floor loss in discrete inventory units; never overdraw the input.
    return tenths<=10?static_cast<unsigned>(std::uint64_t(units)*tenths/10):0;
}
inline bool succeeded(const Record& r) noexcept {
    return r.tick&&probability::succeeds(r.roll,r.winning_faces);
}
// Record only an admitted paid attempt; never infer statistical exposure
// from the number of manufactured assets or successful outcomes alone.
inline bool record(Totals& t,const Record& r) noexcept {
    if(!valid(t)||!r.tick||!r.winning_faces||
       r.winning_faces>=probability::faces||r.roll>=probability::faces||
       t.attempts==UINT64_MAX||
       (succeeded(r)?r.loss_roll!=0:r.loss_roll<1||r.loss_roll>10))return false;
    const auto exposure=annual_research::effective_probability_ppm(r.winning_faces);
    if(exposure>UINT64_MAX-t.effective_ppm)return false;
    ++t.attempts;t.successes+=succeeded(r);t.effective_ppm+=exposure;
    if(!succeeded(r))++t.failures_by_face[r.loss_roll-1];
    return true;
}
}
