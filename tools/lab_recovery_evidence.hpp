#pragma once
#include "lab_evidence_file.hpp"
#include "../core/injury_runtime.hpp"
#include <fstream>
#include <stdexcept>

namespace genesis::lab {
class RecoveryEvidence {
    std::vector<injury::runtime::Evidence> pending_;
    EvidenceFile out_;
    static bool collect(void* context,const injury::runtime::Evidence& e) noexcept {
        auto& self=*static_cast<RecoveryEvidence*>(context);
        // Bounded by the number of living patients and possible wounds.
        if(self.pending_.size()>=descendant_capacity*100)return false;
        try{self.pending_.push_back(e);return true;}catch(...){return false;}
    }
public:
    explicit RecoveryEvidence(const std::string& prefix):out_(prefix+".recovery.csv"){
        if(injury::runtime::sink)throw std::runtime_error("duplicate recovery observer");
        out_.exceptions(std::ios::badbit|std::ios::failbit);
        out_<<"tick,kind,pixel_id,event_id,source,severity,wound_points,care_level,rule,start,due,winning_faces,status,assessed_tick,assessment_roll,health_before,health_after,restored,treatment_tick,provider_id,wood_paid\n";
        injury::runtime::context=this;injury::runtime::sink=collect;
    }
    RecoveryEvidence(const RecoveryEvidence&)=delete;
    RecoveryEvidence& operator=(const RecoveryEvidence&)=delete;
    ~RecoveryEvidence(){injury::runtime::sink=nullptr;injury::runtime::context=nullptr;}
    void drain(){
        for(const auto& e:pending_){
            const auto& a=e.episode;
            if(!injury::valid_episode(a)||!e.tick)throw std::runtime_error("invalid recovery evidence");
            out_<<e.tick<<','<<unsigned(e.kind)<<','<<a.pixel<<','<<a.event<<','<<unsigned(a.source)
                <<','<<a.severity<<','<<a.wound_points<<','<<a.care_level<<','<<a.rule<<','<<a.start
                <<','<<a.due<<','<<a.winning_faces<<','<<unsigned(a.status)<<','<<a.assessed_tick
                <<','<<a.assessment_roll<<','<<e.result.health_before<<','<<e.result.health_after
                <<','<<e.result.restored<<','<<a.treatment_tick<<','<<a.provider
                <<','<<(e.kind==injury::runtime::Kind::treated?injury::runtime::treatment_wood:0)<<'\n';
        }
        pending_.clear();
    }
    void flush(){drain();out_.flush();}
};
}
