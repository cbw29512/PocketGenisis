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
        out_<<"tick,actor_id,tile,before,after,kind,operation,ore_before,ore_after,bin_before,bin_after,tool_before,tool_after,wood_before,wood_after,stone_before,stone_after,store_tile,store_before,store_after,stored_before,stored_after,actor_from,actor_to\n";
        state_<<"tick,tile,progress,discovered,kind,remaining,mine_progress,ore_bin,mine_tool,store_tile,store_progress,stored_ore\n";
        prospecting::context=this;prospecting::sink=collect;
    }
    ProspectingEvidence(const ProspectingEvidence&)=delete;
    ~ProspectingEvidence(){prospecting::sink=nullptr;prospecting::context=nullptr;}
    void drain(){
        for(const auto& r:pending_)out_<<r.tick<<','<<r.actor<<','<<r.tile<<','<<r.before<<','<<r.after<<','<<r.kind<<','<<r.operation<<','<<r.ore_before<<','<<r.ore_after<<','<<r.bin_before<<','<<r.bin_after<<','<<r.tool_before<<','<<r.tool_after<<','<<r.wood_before<<','<<r.wood_after<<','<<r.stone_before<<','<<r.stone_after<<','<<r.store_tile<<','<<r.store_before<<','<<r.store_after<<','<<r.stored_before<<','<<r.stored_after<<','<<r.actor_from<<','<<r.actor_to<<'\n';
        pending_.clear();
    }
    void snapshot(std::uint64_t tick,const terrain_resources::State& minerals){
        // Frame sentinel proves an empty snapshot was actually emitted.
        state_<<tick<<','<<minerals.deposits.size()<<",0,0,0,0,0,0,0,0,0,0\n";
        for(unsigned i=0;i<minerals.deposits.size();++i){const auto& d=minerals.deposits[i];
            if(d.survey_progress)state_<<tick<<','<<i<<','<<unsigned(d.survey_progress)<<','<<unsigned(d.discovered)
                <<','<<(d.discovered?unsigned(d.kind):0)<<','<<(d.discovered?d.remaining:0)<<','<<unsigned(d.mine_progress)<<','<<unsigned(d.ore_bin)<<','<<unsigned(d.mine_tool)<<','<<d.store_tile<<','<<unsigned(d.store_progress)<<','<<unsigned(d.stored_ore)<<'\n';
        }
        state_.flush();
    }
    void flush(){drain();out_.flush();state_.flush();}
};
}
