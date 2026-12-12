#pragma once
#include "lab_evidence_file.hpp"
#include "../core/building_responsibility.hpp"
#include <array>
#include <fstream>
#include <stdexcept>
#include <string>

namespace genesis::lab {
// One appointment and one release per site per tick are sufficient for the
// current owner. Preserve both when a worker dies on the appointment tick.
class CareerPositionEvidence {
    std::array<career::position::Receipt,4*construction::site_count> pending_{};
    std::size_t size_{};
    bool overflow_{};
    EvidenceFile out_;
    static void collect(void* context,const career::position::Receipt& r) noexcept {
        auto& self=*static_cast<CareerPositionEvidence*>(context);
        if(self.size_==self.pending_.size()){self.overflow_=true;return;}
        self.pending_[self.size_++]=r;
    }
    static const char* name(career::position::Event event){
        using E=career::position::Event;
        switch(event){
        case E::appointed:return "appointed";
        case E::death:return "death";
        case E::ruin:return "ruin";
        case E::qualification_lost:return "qualification_lost";
        case E::absence:return "absence";
        case E::worker_missing:return "worker_missing";
        case E::reviewed:return "reviewed";
        case E::transfer:return "transfer";
        case E::retired:return "retired";
        }
        throw std::runtime_error("unknown career position event");
    }
public:
    explicit CareerPositionEvidence(const std::string& prefix):out_(prefix+".career-positions.csv"){
        if(career::position::sink)throw std::runtime_error("career position observer already installed");
        out_.exceptions(std::ios::badbit|std::ios::failbit);
        out_<<"tick,pixel_id,building_local_id,site_slot,role_id,event,since,assignments,vacancies"
#ifdef PG_LAB_FARM_POSITION_EXPERIMENT
            <<",review_age,decision,rank,reconsider_factor,reconsider_bps,required,staffed"
#endif
            <<'\n';
        career::position::context=this;career::position::sink=collect;
    }
    CareerPositionEvidence(const CareerPositionEvidence&)=delete;
    CareerPositionEvidence& operator=(const CareerPositionEvidence&)=delete;
    ~CareerPositionEvidence(){career::position::sink=nullptr;career::position::context=nullptr;}
    void drain(){
        if(overflow_)throw std::runtime_error("career position receipt overflow");
        for(std::size_t i=0;i<size_;++i){
            const auto& r=pending_[i];
            const bool reviewed=r.event==career::position::Event::reviewed;
            if(!r.pixel_id||!r.building_id||!r.since||r.since<r.building_id||
               r.since>r.tick||r.site_slot>=construction::site_count||
               !((construction::kind_at(r.site_slot)==construction::hut&&
                  r.role_id==unsigned(career::registry::Role::shelter_maintainer))
#ifdef PG_LAB_FARM_POSITION_EXPERIMENT
                 ||(construction::kind_at(r.site_slot)==construction::field&&
                    r.role_id==unsigned(career::registry::Role::farmer))
                 ||(construction::kind_at(r.site_slot)==construction::store&&
                    r.role_id==unsigned(career::registry::Role::storekeeper))
                 ||(construction::kind_at(r.site_slot)==construction::enclosure&&
                    r.role_id==unsigned(career::registry::Role::livestock_handler))
#endif
                )||
               r.vacancies>r.assignments||
               r.assignments-r.vacancies!=unsigned(r.event==career::position::Event::appointed||reviewed)||
               (reviewed?(r.review_age<18||r.rank>3||r.factor<50||r.factor>150||
                    r.bps>career::scale||!r.staffed||
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                    !r.required||r.staffed>r.required+1||
#else
                    r.staffed>r.required||
#endif
                    (r.decision!=unsigned(career::Decision::retain)&&r.decision!=unsigned(career::Decision::reconsider)
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                    &&r.decision!=unsigned(career::Decision::retire)
#endif
                    )):
                    bool(r.review_age||r.decision||r.rank||r.factor||r.bps||r.required||r.staffed)))
                throw std::runtime_error("invalid career position receipt");
            out_<<r.tick<<','<<r.pixel_id<<','<<r.building_id<<','<<r.site_slot<<','
                <<r.role_id<<','<<name(r.event)<<','<<r.since<<','<<r.assignments<<','<<r.vacancies;
#ifdef PG_LAB_FARM_POSITION_EXPERIMENT
            out_<<','<<r.review_age<<','<<r.decision<<','<<r.rank<<','<<r.factor<<','<<r.bps
                <<','<<r.required<<','<<r.staffed;
#endif
            out_<<'\n';
        }
        size_=0;
    }
    void flush(){drain();out_.flush();}
};
}
