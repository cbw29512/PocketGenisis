#pragma once
#include "lab_evidence_file.hpp"
#include "../core/livestock.hpp"
#include <array>
#include <fstream>
#include <stdexcept>
#include <string>
namespace genesis::lab {
class LivestockWorkEvidence {
    #ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    std::array<livestock_work::Receipt,5*construction::enclosure_count> pending_{};
#else
    std::array<livestock_work::Receipt,16> pending_{};
#endif
    std::size_t size_{};
    bool overflow_{};
    EvidenceFile out_;
    static void collect(void* context,const livestock_work::Receipt& r) noexcept {
        auto& self=*static_cast<LivestockWorkEvidence*>(context);
        if(self.size_==self.pending_.size()){self.overflow_=true;return;}
        self.pending_[self.size_++]=r;
    }
    static const char* task(const livestock_work::Receipt& r){
        using T=livestock::Task;
        const auto& a=r.before;const auto& b=r.after;
        // Check actual debits and credits, not inferred productivity.
        switch(static_cast<T>(r.task)){
        case T::capture:
            if(b.herd==a.herd+1&&a.wild==b.wild+1)return "capture";
            break;
        case T::harvest:
            if(a.herd==b.herd+1&&r.species<wildlife::species_count&&
               b.meat==a.meat+wildlife::yield[r.species])return "harvest";
            break;
        case T::supply_food:
            if(a.source_food>b.source_food&&b.pen_food>a.pen_food&&
               a.source_food-b.source_food==b.pen_food-a.pen_food)return "supply_food";
            break;
        case T::supply_water:
            if(a.source_water>b.source_water&&b.pen_water>a.pen_water&&
               a.source_water-b.source_water==b.pen_water-a.pen_water)return "supply_water";
            break;
        case T::store_fodder:
            if(a.source_food>b.source_food&&b.fodder>a.fodder&&
               a.source_food-b.source_food==b.fodder-a.fodder)return "store_fodder";
            break;
        default:break;
        }
        throw std::runtime_error("livestock work resource delta mismatch");
    }
    void stocks(const livestock_work::Stocks& s){
        out_<<','<<s.herd<<','<<s.wild<<','<<s.meat<<','<<s.source_food<<','<<s.source_water
            <<','<<s.pen_food<<','<<s.pen_water<<','<<s.fodder;
    }
public:
    explicit LivestockWorkEvidence(const std::string& prefix):out_(prefix+".livestock-work.csv"){
        if(livestock_work::sink)throw std::runtime_error("livestock observer already installed");
        out_.exceptions(std::ios::badbit|std::ios::failbit);
        out_<<"tick,actor_id,community_id,retained_level,source_tile,pen_tile,task,species,role_id";
        for(const char* label:{"before","after"})
            for(const char* field:{"herd","wild","meat","source_food","source_water","pen_food","pen_water","fodder"})
                out_<<','<<field<<'_'<<label;
        out_<<'\n';
        livestock_work::context=this;livestock_work::sink=collect;
    }
    LivestockWorkEvidence(const LivestockWorkEvidence&)=delete;
    LivestockWorkEvidence& operator=(const LivestockWorkEvidence&)=delete;
    ~LivestockWorkEvidence(){livestock_work::context=nullptr;livestock_work::sink=nullptr;}
    void drain(){
        if(overflow_)throw std::runtime_error("livestock work evidence overflow");
        for(std::size_t i=0;i<size_;++i){
            const auto& r=pending_[i];
            if(!r.actor||r.level>5||(r.level&&!r.community)||
               r.source_tile>=std::size_t(width)*height||r.pen_tile>=std::size_t(width)*height||
               r.species>=wildlife::species_count||
               r.role!=(r.actor>=3?unsigned(career::registry::Role::livestock_handler):0u))
                throw std::runtime_error("invalid livestock work attribution");
            out_<<r.tick<<','<<r.actor<<','<<r.community<<','<<r.level<<','<<r.source_tile
                <<','<<r.pen_tile<<','<<task(r)<<','<<r.species<<','<<r.role;
            stocks(r.before);stocks(r.after);out_<<'\n';
        }
        size_=0;
    }
    void flush(){drain();out_.flush();}
};
}
