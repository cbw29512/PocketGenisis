#pragma once
#include "../core/raw_hide_store.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "../core/hide_work_runtime.hpp"
#include <fstream>
#include <string>
#endif
#include <ostream>
#include <stdexcept>

namespace genesis::lab::materials {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
// Bounded local material actions per tick. No lifetime receipt storage.
class ProcessingEvidence {
    std::array<hides::runtime::Receipt,hides::slots> pending_{};
    unsigned count_{};
    bool fault_{};
    std::uint64_t converted_{},tick_{};
    std::ofstream out_;
    static void collect(void* context,const hides::runtime::Receipt& r) noexcept {
        auto& self=*static_cast<ProcessingEvidence*>(context);
        if(self.count_>=self.pending_.size()){self.fault_=true;return;}
        self.pending_[self.count_++]=r;
    }
public:
    ProcessingEvidence(const std::string& prefix,const hides::Store& origin,std::uint64_t tick)
        :converted_(origin.converted),tick_(tick),out_(prefix+".material-work.csv"){
        if(hides::runtime::sink)throw std::runtime_error("material observer already installed");
        out_.exceptions(std::ios::badbit|std::ios::failbit);
        out_<<"tick,actor_id,community_id,tile,water_before,water_after,stone_before,stone_after,converted_total\n";
        hides::runtime::context=this;hides::runtime::sink=collect;
    }
    ProcessingEvidence(const ProcessingEvidence&)=delete;
    ProcessingEvidence& operator=(const ProcessingEvidence&)=delete;
    ~ProcessingEvidence(){hides::runtime::sink=nullptr;hides::runtime::context=nullptr;}
    void drain(const hides::Store& stock,std::uint64_t tick){
        if(fault_||tick<=tick_||tick-tick_!=1||stock.converted<converted_||
           stock.converted-converted_!=count_)
            throw std::runtime_error("unreconciled material work");
        for(unsigned i=0;i<count_;++i){
            const auto& r=pending_[i];
            if(r.actor<3||!r.community||r.tick!=tick||r.converted!=converted_+i+1||
               r.tile>=std::size_t(width)*height||!r.water_before||
               r.water_before-1!=r.water_after||!r.stone_before||
               r.stone_before-1!=r.stone_after)
                throw std::runtime_error("invalid material work receipt");
            out_<<r.tick<<','<<r.actor<<','<<r.community<<','<<r.tile<<','
                <<r.water_before<<','<<r.water_after<<','<<r.stone_before<<','
                <<r.stone_after<<','<<r.converted<<'\n';
        }
        converted_=stock.converted;tick_=tick;count_=0;
    }
    void flush(){out_.flush();}
};
#endif
// Observer-only snapshots. Stocks and lifetime flows are distinct.
// No additional saved counters, RNG draws or per-tick population scans.
inline void header(std::ostream& out) {
    out<<"tick,raw_stock,prepared_stock,raw_lots,prepared_locations,"
         "produced_total,spoiled_total,discarded_total,converted_total,"
         "water_used_total,stone_used_total,work_used_total"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
         ",garments_made,protective_attempts,protective_assemblies,protective_hide,protective_binding,protective_hide_scrap,protective_binding_scrap"
#endif
         "\n";
}
inline void snapshot(std::ostream& out,const hides::Store& s,std::uint64_t tick) {
    if(!hides::valid(s,tick))
        throw std::runtime_error("invalid material evidence ledger");
    std::uint64_t prepared=0;
    for(unsigned n=0;n<s.prepared_count;++n)prepared+=s.prepared[n].units;
    out<<tick<<','<<hides::balance(s)<<','<<prepared<<','<<s.count<<','
       <<s.prepared_count<<','<<s.produced<<','<<s.spoiled<<','<<s.discarded
       <<','<<s.converted<<','<<s.water_used<<','<<s.stone_used<<','
       <<s.work_used;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    out<<','<<s.garments_made<<','<<s.protective_attempts<<','<<s.protective_assemblies
       <<','<<s.protective_hide<<','<<s.protective_binding
       <<','<<s.protective_hide_scrap<<','<<s.protective_binding_scrap;
#endif
    out<<'\n';
    if(!out)throw std::runtime_error("material evidence output failed");
}
}
