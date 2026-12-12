#pragma once
#include "lab_evidence_file.hpp"
#include "../core/work_accident_runtime.hpp"
#include <fstream>
#include <stdexcept>
namespace genesis::lab {
class WorkAccidentEvidence {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    std::vector<work_accident::Receipt> pending_;
#else
    work_accident::Receipt pending_{};
    bool has_{};
#endif
    EvidenceFile out_;
    static bool collect(void* context,const work_accident::Receipt& r) noexcept {
        auto& self=*static_cast<WorkAccidentEvidence*>(context);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(self.pending_.size()>=descendant_capacity)return false;
        try{self.pending_.push_back(r);return true;}catch(...){return false;}
#else
        if(self.has_)return false;
        self.pending_=r;self.has_=true;return true;
#endif
    }
public:
    explicit WorkAccidentEvidence(const std::string& prefix):out_(prefix+".work-accidents.csv"){
        if(work_accident::sink)throw std::runtime_error("duplicate work accident observer");
        out_.exceptions(std::ios::badbit|std::ios::failbit);
        out_<<"tick,actor_id,role_id,x,y,event_id,winning_faces,total_faces,roll,damage_roll,health_before,health_after,damage,injury_severity,canceled_cause"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            ",severity_roll,detail_roll"
#endif
            "\n";
        work_accident::context=this;work_accident::sink=collect;
    }
    WorkAccidentEvidence(const WorkAccidentEvidence&)=delete;
    WorkAccidentEvidence& operator=(const WorkAccidentEvidence&)=delete;
    ~WorkAccidentEvidence(){work_accident::sink=nullptr;work_accident::context=nullptr;}
    void drain(){
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        for(const auto& r:pending_){
#else
        if(!has_)return;
        const auto& r=pending_;
#endif
        const auto& e=r.work;
        const bool canceled=r.canceled_cause!=0;
        if(!e.tick||e.actor<3||!career::work_time::tracked(e.role)||
           (canceled?(!work_accident::earlier_death(r.canceled_cause)||r.roll!=work_accident::faces||
             r.damage_roll!=work_accident::faces||r.before||r.after||r.damage):
             (r.roll>=work_accident::faces||!r.before||r.before>100||
              r.after>r.before||r.before-r.after!=r.damage)))
            throw std::runtime_error("invalid work accident evidence");
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        const bool occurred=!canceled&&r.roll<work_accident::winning_faces;
        const event_magnitude::Damage actual{r.severity_roll,r.detail_roll};
        if(!event_magnitude::valid(r.severity_roll,occurred)||
           (occurred?(!actual.valid()||actual.coordinate()!=r.damage_roll||
                        r.severity()!=r.severity_roll):r.detail_roll||r.damage_roll!=work_accident::faces))
            throw std::runtime_error("invalid occupational magnitude evidence");
#endif
        out_<<e.tick<<','<<e.actor<<','<<e.role<<','<<e.x<<','<<e.y<<','<<r.event<<','
            <<(canceled?0:work_accident::winning_faces)<<','<<work_accident::faces<<','<<r.roll<<','
            <<r.damage_roll<<','<<r.before<<','<<r.after<<','<<r.damage<<','<<r.severity()<<','<<r.canceled_cause
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            <<','<<r.severity_roll<<','<<r.detail_roll
#endif
            <<'\n';
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        }
        pending_.clear();
#else
        has_=false;
#endif
    }
    void flush(){drain();out_.flush();}
};
}
