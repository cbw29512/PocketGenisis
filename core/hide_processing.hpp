#pragma once
#include "raw_hide_store.hpp"

namespace genesis::hides {
// Isolated transaction candidate, not an admitted work scheduler or
// discovery. A caller must supply qualified access and one real work unit.
// One raw unit, one water unit and one stone/tool-material unit are paid.
// These abstract inputs are provisional, not a historical tanning recipe.
inline bool prepare_one(Store& s,std::uint64_t tick,std::size_t tile,
                        Tile& resources,unsigned& work_budget,
                        bool qualified) noexcept {
    if(!qualified||!work_budget||!resources.water||!resources.stone||
       tile>=std::size_t(width)*height||!valid(s,tick))return false;
    unsigned raw=0;
    while(raw<s.count&&s.lots[raw].tile!=tile)++raw;
    if(raw==s.count)return false;
    unsigned dest=0;
    while(dest<s.prepared_count&&s.prepared[dest].tile<tile)++dest;
    const bool existing=dest<s.prepared_count&&s.prepared[dest].tile==tile;
    if(existing){
        if(s.prepared[dest].units==std::numeric_limits<std::uint16_t>::max())return false;
    }else if(s.prepared_count==slots)return false;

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
