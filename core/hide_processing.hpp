#pragma once
#include "raw_hide_store.hpp"

namespace genesis::hides {
// Shared read-only availability check. Search uses the exact same input,
// expiry and output capacity gates as the committing transaction.
struct Preparation {unsigned raw{},dest{};bool existing{},ready{};};
inline Preparation plan(const Store& s,std::uint64_t tick,std::size_t tile,
                        const Tile& resources) noexcept {
    if(s.fault||s.count>slots||s.prepared_count>prepared_slots||!resources.water||
       !resources.stone||tile>=std::size_t(width)*height)return {};
    unsigned raw=0;
    while(raw<s.count&&(s.lots[raw].tile!=tile||s.lots[raw].expires<=tick))++raw;
    if(raw==s.count||!s.lots[raw].units)return {};
    unsigned first=0,last=s.prepared_count;
    while(first<last){
        const auto mid=first+(last-first)/2;
        if(s.prepared[mid].tile<tile)first=mid+1;
        else last=mid;
    }
    const auto dest=first;
    const bool existing=dest<s.prepared_count&&s.prepared[dest].tile==tile;
    if(existing){
        if(s.prepared[dest].units==std::numeric_limits<std::uint16_t>::max())return {};
    }else if(s.prepared_count==prepared_slots)return {};
    return {raw,dest,existing,true};
}
// One raw unit, one water unit and one stone/tool-material unit are paid.
// The existing abstract inputs remain unchanged.
inline bool prepare_one(Store& s,std::uint64_t tick,std::size_t tile,
                        Tile& resources,unsigned& work_budget,
                        bool qualified) noexcept {
    if(!qualified||!work_budget||!valid(s,tick))return false;
    const auto choice=plan(s,tick,tile,resources);
    if(!choice.ready)return false;
    const auto raw=choice.raw,dest=choice.dest;
    const bool existing=choice.existing;

    // All rejection checks precede all debits. No partial transaction.
    --resources.water;--resources.stone;--work_budget;
    if(!--s.lots[raw].units){
        for(unsigned n=raw+1;n<s.count;++n)s.lots[n-1]=s.lots[n];
        s.lots[--s.count]={};
    }
    if(!existing){
        for(unsigned n=s.prepared_count;n>dest;--n)s.prepared[n]=s.prepared[n-1];
        s.prepared[dest]={static_cast<std::uint16_t>(tile),0};
        ++s.prepared_count;
    }
    ++s.prepared[dest].units;
    ++s.converted;++s.water_used;++s.stone_used;++s.work_used;
    return true;
}
}
