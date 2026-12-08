#pragma once
#include "annual_research.hpp"
#include <array>
#include <cstdint>
#include <limits>
#include <utility>

namespace genesis::discovery::community_lifecycle {
inline constexpr unsigned version=1;
// Dead communities have no operating knowledge. Keep cumulative research
// accounting in constant-size state; stable IDs are never issued again.
struct Totals {
    std::uint64_t communities{},attempts{},failures{},advances{};
    std::uint64_t configured_ppm{},effective_ppm{},contributors_year{},contributors{};
};
inline bool add(std::uint64_t& total,std::uint64_t value) noexcept {
    if(value>UINT64_MAX-total)return false;
    total+=value;return true;
}
inline bool valid(const Totals& t,std::uint64_t year) noexcept {
    return t.failures<=t.attempts&&t.advances==t.attempts-t.failures&&
        annual_research::exposure_valid(t.configured_ppm,t.attempts)&&
        annual_research::exposure_valid(t.effective_ppm,t.attempts)&&
        t.configured_ppm%100==0&&t.effective_ppm%1000==0&&
        t.advances<=t.effective_ppm/1000&&
        (t.effective_ppm/999000<t.attempts||
         (t.effective_ppm/999000==t.attempts&&t.effective_ppm%999000==0))&&
        t.contributors_year<=year&&bool(t.contributors_year)==bool(t.contributors)&&
        (t.communities||!(t.attempts||t.contributors));
}
// Shared checked totals for retired and operating communities. Preserve
// historical exposure without silently wrapping counters after long runs.
template<class Annual>
inline bool add_annual(Totals& t,const Annual& a) noexcept {
    return add(t.attempts,a.attempts)&&add(t.failures,a.failures)&&
        add(t.advances,a.advances)&&add(t.configured_ppm,a.configured_ppm)&&
        add(t.effective_ppm,a.effective_ppm);
}
template<class State>
inline bool aggregate(const State& s,std::uint64_t year,Totals& out) noexcept {
    if(s.community_count>s.communities.size()||!valid(s.retired_communities,year))return false;
    auto t=s.retired_communities;
    if(t.contributors_year!=year){t.contributors_year=0;t.contributors=0;}
    if(!add(t.communities,s.community_count))return false;
    for(std::uint32_t i=0;i<s.community_count;++i){
        const auto& c=s.communities[i];
        if(c.contributors_year==year&&c.contributors){
            t.contributors_year=year;
            if(!add(t.contributors,c.contributors))return false;
        }
        for(const auto& a:c.annual)if(!add_annual(t,a))return false;
    }
    if(!valid(t,year)||t.advances!=s.successes||t.failures>s.failures||
       t.attempts>s.attempts)return false;
    out=t;return true;
}
// Only the existing holder reconciler can call this, after dropping dead
// holders and abandoning their experiments. No extra RNG or knowledge loss.
template<class State>
inline bool compact(State& s,std::uint64_t year,std::uint16_t absent) noexcept {
    constexpr auto capacity=std::tuple_size<decltype(s.communities)>::value;
    if(s.community_count>capacity||s.holder_count>s.holders.size()||
       s.experiment_count>s.experiments.size()||!valid(s.retired_communities,year))
        return false;
    std::array<bool,capacity> occupied{};
    for(std::uint32_t i=0;i<s.holder_count;++i){
        const auto c=s.holders[i].community;
        if(c==absent)continue;
        if(c>=s.community_count)return false;
        occupied[c]=true;
    }
    for(std::uint32_t i=0;i<s.experiment_count;++i){
        const auto c=s.experiments[i].community;
        if(c!=absent&&(c>=s.community_count||!occupied[c]))return false;
    }
    auto totals=s.retired_communities;
    // Preflight before moving any community or remapping any reference.
    for(std::uint32_t i=0;i<s.community_count;++i){
        if(occupied[i])continue;
        const auto& c=s.communities[i];
        if(!add(totals.communities,1))return false;
        for(const auto& a:c.annual){
            if(a.level||!add_annual(totals,a))return false;
        }
        if(c.contributors_year==year&&c.contributors){
            if(totals.contributors_year!=year){
                totals.contributors_year=year;totals.contributors=0;
            }
            if(!add(totals.contributors,c.contributors))return false;
        }
    }
    if(!valid(totals,year))return false;
    std::array<std::uint16_t,capacity> remap{};remap.fill(absent);
    std::uint32_t write=0;
    for(std::uint32_t i=0;i<s.community_count;++i){
        if(!occupied[i])continue;
        remap[i]=static_cast<std::uint16_t>(write);
        if(write!=i)s.communities[write]=std::move(s.communities[i]);
        ++write;
    }
    for(auto i=write;i<s.community_count;++i)s.communities[i]={};
    for(std::uint32_t i=0;i<s.holder_count;++i){
        auto& c=s.holders[i].community;
        if(c!=absent)c=remap[c];
    }
    for(std::uint32_t i=0;i<s.experiment_count;++i){
        auto& c=s.experiments[i].community;
        if(c!=absent)c=remap[c];
    }
    s.community_count=write;s.retired_communities=totals;
    return true;
}
}
