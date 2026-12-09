#pragma once
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
#error "Manufacturing receipts require the unified laboratory profile"
#endif
#include "world.hpp"
#include "production_trial.hpp"
#include "material_tools.hpp"
#include <vector>

namespace genesis::military::production {
// Abstract in-game stock and work units only. Retain the complete paid
// attempt, including failures, instead of inferring work from output.
inline constexpr unsigned version=2;
inline constexpr std::size_t limit=history_capacity;
struct Receipt {
    production_trial::Record trial{};
    std::uint64_t community{},asset{},paid_before{},paid_after{};
    std::uint16_t tile{},condition{},planned_a{},planned_b{},before_a{},before_b{},after_a{},after_b{};
    std::uint8_t tool_before{},tool_after{};
    production_trial::LossTable loss{};
};
inline constexpr std::size_t wire_bytes=29+4*8+8*2+2+10;
inline bool valid(const Receipt& r,std::uint64_t tick,std::uint64_t next_id) noexcept {
    const bool success=production_trial::succeeded(r.trial);
    if(!production_trial::valid(r.trial,tick,next_id)||!r.trial.tick||!r.community||
       r.tile>=std::size_t(width)*height||!r.condition||
       !r.planned_a||!r.planned_b||r.before_a<r.planned_a||r.before_b<r.planned_b||
       !r.tool_before||r.tool_before>construction::tools::durability||
       r.tool_after!=r.tool_before-1||r.paid_before==UINT64_MAX||
       r.paid_after!=r.paid_before+1||bool(r.asset)!=success||
       !production_trial::valid(r.loss))return false;
    const auto loss=success?10:r.loss[r.trial.loss_roll-1];
    return r.after_a==r.before_a-production_trial::lost(r.planned_a,loss)&&
        r.after_b==r.before_b-production_trial::lost(r.planned_b,loss);
}
struct Totals {
    production_trial::Totals trials{};
    std::uint64_t used_a{},used_b{},scrap_a{},scrap_b{};
};
// A compacted prefix contains only fully retired output and completed
// attempts. Its digest and totals must be reconstructed by the host
// from the committed archive before accepting a restored checkpoint.
inline constexpr std::uint64_t initial_hash=UINT64_C(14695981039346656037);
struct Prefix {
    Totals totals{};
    std::uint64_t last_tick{},last_asset{},hash{initial_hash};
};
inline bool valid(const Prefix& p,std::uint64_t tick) noexcept {
    const auto& t=p.totals;
    if(!production_trial::valid(t.trials)||p.last_tick>tick||
       bool(p.last_tick)!=bool(t.trials.attempts)||
       bool(p.last_asset)!=bool(t.trials.successes)||t.trials.successes>p.last_asset)return false;
    if(!t.trials.attempts)return p.hash==initial_hash&&!t.used_a&&!t.used_b&&!t.scrap_a&&!t.scrap_b;
    return true;
}
inline bool accumulate(Totals& out,const Receipt& r) noexcept {
    auto staged=out;
    if(!production_trial::record(staged.trials,r.trial))return false;
    const auto a=unsigned(r.before_a-r.after_a),b=unsigned(r.before_b-r.after_b);
    auto& sum_a=r.asset?staged.used_a:staged.scrap_a;
    auto& sum_b=r.asset?staged.used_b:staged.scrap_b;
    if(a>UINT64_MAX-sum_a||b>UINT64_MAX-sum_b)return false;
    sum_a+=a;sum_b+=b;out=staged;return true;
}
inline bool summarize(const std::vector<Receipt>& rows,std::uint64_t tick,
        std::uint64_t next_id,Totals& out,const Prefix& prefix={}) noexcept {
    out=prefix.totals;
    if(rows.size()>limit||!valid(prefix,tick)||
       (!rows.empty()&&rows.front().trial.tick<=prefix.last_tick))return false;
    std::uint64_t previous_tick=prefix.last_tick,previous_asset=prefix.last_asset;
    for(std::size_t i=0;i<rows.size();++i){
        const auto& r=rows[i];
        if(!valid(r,tick,next_id)||r.trial.tick<previous_tick||
           (r.asset&&r.asset<=previous_asset)||!accumulate(out,r))return false;
        // Multiple workers may finish in the same tick, but one actor
        // cannot purchase a second attempt using another local lot.
        for(std::size_t j=i;j>0&&rows[j-1].trial.tick==r.trial.tick;--j)
            if(rows[j-1].trial.actor==r.trial.actor)return false;
        previous_tick=r.trial.tick;
        if(r.asset)previous_asset=r.asset;
    }
    return true;
}
inline bool matches(const production_trial::Totals& a,const production_trial::Totals& b) noexcept {
    return a.attempts==b.attempts&&a.successes==b.successes&&a.effective_ppm==b.effective_ppm&&
        a.failures_by_face==b.failures_by_face;
}
inline bool matches(const Prefix& a,const Prefix& b) noexcept {
    return matches(a.totals.trials,b.totals.trials)&&a.totals.used_a==b.totals.used_a&&
        a.totals.used_b==b.totals.used_b&&a.totals.scrap_a==b.totals.scrap_a&&
        a.totals.scrap_b==b.totals.scrap_b&&a.last_tick==b.last_tick&&
        a.last_asset==b.last_asset&&a.hash==b.hash;
}
inline bool matches(const production_trial::Record& a,const production_trial::Record& b) noexcept {
    return a.tick==b.tick&&a.actor==b.actor&&a.organization==b.organization&&
        a.winning_faces==b.winning_faces&&a.roll==b.roll&&a.loss_roll==b.loss_roll;
}
}
