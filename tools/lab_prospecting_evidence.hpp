#pragma once
#include "lab_evidence_file.hpp"
#include "../core/prospecting_runtime.hpp"
#include <vector>
namespace genesis::lab {
// Never retain an unbounded history in memory. Completed paid actions
// are drained per tick and only the surveyed portion is snapshotted.
class ProspectingEvidence {
    std::vector<prospecting::Receipt> pending_;
    EvidenceFile out_,state_;
    static bool collect(void* context,const prospecting::Receipt& row) noexcept {
        auto& self=*static_cast<ProspectingEvidence*>(context);
        if(self.pending_.size()>=descendant_capacity)return false;
        try{self.pending_.push_back(row);return true;}catch(...){return false;}
    }
public:
    explicit ProspectingEvidence(const std::string& prefix):out_(prefix+".prospecting.csv"),state_(prefix+".prospecting-state.csv"){
        if(prospecting::sink)throw std::runtime_error("duplicate prospecting evidence owner");
        out_.exceptions(std::ios::failbit|std::ios::badbit);state_.exceptions(std::ios::failbit|std::ios::badbit);
        out_<<"tick,actor_id,tile,before,after,kind\n";
        state_<<"tick,tile,progress,discovered,kind,remaining\n";
        prospecting::context=this;prospecting::sink=collect;
    }
    ProspectingEvidence(const ProspectingEvidence&)=delete;
    ~ProspectingEvidence(){prospecting::sink=nullptr;prospecting::context=nullptr;}
    void drain(){
        for(const auto& r:pending_)out_<<r.tick<<','<<r.actor<<','<<r.tile<<','<<r.before<<','<<r.after<<','<<r.kind<<'\n';
        pending_.clear();
    }
    void snapshot(std::uint64_t tick,const terrain_resources::State& minerals){
        // Frame sentinel proves an empty snapshot was actually emitted.
        state_<<tick<<','<<minerals.deposits.size()<<",0,0,0,0\n";
        for(unsigned i=0;i<minerals.deposits.size();++i){const auto& d=minerals.deposits[i];
            if(d.survey_progress)state_<<tick<<','<<i<<','<<unsigned(d.survey_progress)<<','<<unsigned(d.discovered)
                <<','<<(d.discovered?unsigned(d.kind):0)<<','<<(d.discovered?d.remaining:0)<<'\n';
        }
        state_.flush();
    }
    void flush(){drain();out_.flush();state_.flush();}
};
}
