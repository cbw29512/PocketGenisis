#pragma once
#include "lab_evidence_file.hpp"
#include "../core/carrying_runtime.hpp"
#include <memory>
#include <stdexcept>
namespace genesis::lab {
class CarryingEvidence {
    std::unique_ptr<carrying::Receipt[]> pending_=std::make_unique<carrying::Receipt[]>(live_capacity);
    unsigned count_{};bool overflow_{};
    EvidenceFile work_,stocks_;
    std::uint64_t made_{},trips_{};
    static void collect(void* context,const carrying::Receipt& r) noexcept {
        auto& self=*static_cast<CarryingEvidence*>(context);
        if(self.count_>=live_capacity){self.overflow_=true;return;}
        self.pending_[self.count_++]=r;
    }
public:
    CarryingEvidence(const std::string& prefix,const carrying::Assets& origin)
        :work_(prefix+".carrying-work.csv"),stocks_(prefix+".carrying-stocks.csv"),made_(origin.made),trips_(origin.trips){
        if(carrying::sink)throw std::runtime_error("duplicate carrying observer");
        work_<<"tick,actor_id,recipient_id,community_id,made,trips,gathered,kind,source,destination,retained_level,wear_before,wear_after,binding_before,wood_before,food_before,food_after,binding_after,wood_after\n";
        stocks_<<"tick,kind,tile,remaining,made,trips\n";
        carrying::sink=collect;carrying::context=this;
    }
    CarryingEvidence(const CarryingEvidence&)=delete;
    ~CarryingEvidence(){carrying::sink=nullptr;carrying::context=nullptr;}
    void drain(const carrying::Assets& assets,std::uint64_t tick){
        if(overflow_)throw std::runtime_error("carrying receipt capacity");
        for(unsigned i=0;i<count_;++i){
            const auto& r=pending_[i];
            using K=carrying::Kind;
            const auto kind=static_cast<K>(r.kind);
            if(r.tick!=tick||r.actor<3||r.recipient<3||r.actor==r.recipient||!r.community||
               !r.level||r.level>5||r.source>=std::size_t(width)*height||
               r.destination>=std::size_t(width)*height||!construction::channel_adjacent(r.source,r.destination)||
               r.source==r.destination||(kind!=K::make&&(r.binding_before!=r.binding_after||r.wood_before!=r.wood_after))||
               (kind==K::make? (r.wear_before||r.wear_after!=carrying::durability||!r.binding_before||!r.wood_before||
               r.food_before!=r.food_after||r.binding_after+1!=r.binding_before||r.wood_after+1!=r.wood_before||r.made!=made_+1||r.trips!=trips_):
               (kind==K::deliver? (!r.wear_before||r.wear_before>carrying::durability||r.wear_after+1!=r.wear_before||
                r.food_before<portable::local_surplus+2||r.food_after+2!=r.food_before||r.made!=made_||r.trips!=trips_+1||r.gathered<2):
                (kind!=K::return_empty||!r.wear_before||r.wear_before>carrying::durability||
                r.wear_after!=r.wear_before||r.food_before!=r.food_after||r.made!=made_||r.trips!=trips_))))
                throw std::runtime_error("invalid paid carrying receipt");
            made_=r.made;trips_=r.trips;
            work_<<r.tick<<','<<r.actor<<','<<r.recipient<<','<<r.community<<','<<r.made<<','<<r.trips<<','<<r.gathered
                <<','<<r.kind<<','<<r.source<<','<<r.destination<<','<<r.level<<','<<r.wear_before<<','<<r.wear_after
                <<','<<r.binding_before<<','<<r.wood_before<<','<<r.food_before<<','<<r.food_after<<','<<r.binding_after<<','<<r.wood_after<<'\n';
        }
        count_=0;
        if(assets.made!=made_||assets.trips!=trips_)throw std::runtime_error("carrying totals mismatch");
    }
    void snapshot(const carrying::Assets& a,std::uint64_t tick){
        if(!carrying::valid(a)||a.made!=made_||a.trips!=trips_)throw std::runtime_error("invalid carrying stocks");
        stocks_<<tick<<",boundary,0,0,"<<a.made<<','<<a.trips<<'\n';
        for(unsigned i=0;i<a.remaining.size();++i)if(a.remaining[i])
            stocks_<<tick<<",stock,"<<i<<','<<unsigned(a.remaining[i])<<','<<a.made<<','<<a.trips<<'\n';
        work_.flush();stocks_.flush();
    }
};
}
