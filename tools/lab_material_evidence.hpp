#pragma once
#include "../core/raw_hide_store.hpp"
#include <ostream>
#include <stdexcept>

namespace genesis::lab::materials {
// Observer-only snapshots. Stocks and lifetime flows are distinct.
// No additional saved counters, RNG draws or per-tick population scans.
inline void header(std::ostream& out) {
    out<<"tick,raw_stock,prepared_stock,raw_lots,prepared_locations,"
         "produced_total,spoiled_total,discarded_total,converted_total,"
         "water_used_total,stone_used_total,work_used_total\n";
}
inline void snapshot(std::ostream& out,const hides::Store& s,std::uint64_t tick) {
    if(!hides::valid(s,tick))
        throw std::runtime_error("invalid material evidence ledger");
    std::uint64_t prepared=0;
    for(unsigned n=0;n<s.prepared_count;++n)prepared+=s.prepared[n].units;
    out<<tick<<','<<hides::balance(s)<<','<<prepared<<','<<s.count<<','
       <<s.prepared_count<<','<<s.produced<<','<<s.spoiled<<','<<s.discarded
       <<','<<s.converted<<','<<s.water_used<<','<<s.stone_used<<','
       <<s.work_used<<'\n';
    if(!out)throw std::runtime_error("material evidence output failed");
}
}
