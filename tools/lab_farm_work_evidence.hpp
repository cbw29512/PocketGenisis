#pragma once
#include "lab_evidence_file.hpp"
#include "../core/agriculture.hpp"
#include <array>
#include <fstream>
#include <stdexcept>
#include <string>

namespace genesis::lab {
// The full-engine work owner currently selects one crop task per tick.
// Extra bounded space allows observation of multiple legitimate producers;
// overflow is fatal to evidence, never silently dropped or used as gameplay.
class FarmWorkEvidence {
    std::array<farm_work::Receipt,16> pending_{};
    std::size_t count_{};
    bool overflow_{};
    EvidenceFile out_;
    static void collect(void* context,const farm_work::Receipt& r) noexcept {
        auto& self=*static_cast<FarmWorkEvidence*>(context);
        if(self.count_==self.pending_.size()){self.overflow_=true;return;}
        self.pending_[self.count_++]=r;
    }
    static const char* task_name(unsigned task) {
        using agriculture::Task;
        switch(static_cast<Task>(task)){
        case Task::plant:return "plant";
        case Task::tend:return "tend";
        case Task::harvest:return "harvest";
#ifdef PG_LIVESTOCK_PROBE
        case Task::distribute:return "distribute";
#endif
#ifdef PG_FARM_SEED_SUPPLY_PROBE
        case Task::supply_seed:return "supply_seed";
#endif
        default:throw std::runtime_error("unknown farm task");
        }
    }
public:
    explicit FarmWorkEvidence(const std::string& prefix):out_(prefix+".farm-work.csv"){
        if(farm_work::sink)throw std::runtime_error("farm work observer already installed");
        out_.exceptions(std::ios::badbit|std::ios::failbit);
        out_<<"tick,actor_id,learner_id,site_slot,tile,task,stage_before,stage_after,food_before,food_after,water_before,water_after,community_id,retained_level,actor_knows,lesson_mask,role_id";
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        out_<<",barter_partner_id,barter_partner_community,barter_destination,barter_food_before,barter_food_after,barter_water_before,barter_water_after,barter_units,trade_source_polity,trade_destination_polity,trade_source_chair,trade_destination_chair,trade_source_slot,trade_destination_slot,trade_field_index";
#endif
        out_<<'\n';
        farm_work::context=this;farm_work::sink=collect;
    }
    FarmWorkEvidence(const FarmWorkEvidence&)=delete;
    FarmWorkEvidence& operator=(const FarmWorkEvidence&)=delete;
    ~FarmWorkEvidence(){farm_work::sink=nullptr;farm_work::context=nullptr;}
    void drain(){
        if(overflow_)throw std::runtime_error("farm work evidence overflow");
        for(std::size_t i=0;i<count_;++i){
            const auto& r=pending_[i];
            if(!r.actor_id||r.actor_id==r.learner_id||(r.learner_id&&r.learner_id<3)||
               r.site_slot>=construction::site_count||
               construction::kind_at(r.site_slot)!=construction::field||
               r.tile>=std::size_t(width)*height||r.stage_before>4||r.stage_after>4||
               r.retained_level>5||r.lesson_mask>7||
               (r.retained_level&&!r.community)||
               (r.actor_id>=3&&r.role_id!=static_cast<unsigned>(agriculture::role_for_task(static_cast<agriculture::Task>(r.task))))||
               (r.actor_id<3&&r.role_id))
                throw std::runtime_error("invalid farm work receipt");
            out_<<r.tick<<','<<r.actor_id<<','<<r.learner_id<<','<<r.site_slot<<','<<r.tile<<','
                <<task_name(r.task)<<','<<r.stage_before<<','<<r.stage_after<<','<<r.food_before
                <<','<<r.food_after<<','<<r.water_before<<','<<r.water_after<<','<<r.community<<','<<r.retained_level
                <<','<<(r.actor_knows?1:0)<<','<<r.lesson_mask<<','<<r.role_id;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            const auto& b=r.barter;
            out_<<','<<b.partner<<','<<b.partner_community<<','<<b.destination<<','<<b.food_before
                <<','<<b.food_after<<','<<b.water_before<<','<<b.water_after<<','<<b.units<<','<<b.authority.source
                <<','<<b.authority.destination<<','<<b.authority.source_chair<<','<<b.authority.destination_chair
                <<','<<b.authority.source_slot<<','<<b.authority.destination_slot<<','<<b.authority.field_slot;
#endif
            out_<<'\n';
        }
        count_=0;
    }
    void flush(){drain();out_.flush();}
};
}
