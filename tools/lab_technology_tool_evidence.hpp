#pragma once
#include "lab_evidence_file.hpp"
#include "../core/technology_tool_evidence.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "../core/construction.hpp"
#include <array>
#endif
#include <fstream>
#include <stdexcept>
#include <string>
namespace genesis::lab {
// Unified construction can advance each active physical site once per tick.
// Legacy profiles retain one receipt. All I/O is outside the tick.
class TechnologyToolEvidence {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    std::array<technology_effects::ToolReceipt,construction::site_count> pending_{};
    std::size_t count_{};
#else
    technology_effects::ToolReceipt pending_{};
    bool pending_valid_{};
#endif
    bool overflow_{};
    EvidenceFile out_;
    static void collect(void* context,const technology_effects::ToolReceipt& event) noexcept {
        auto& self=*static_cast<TechnologyToolEvidence*>(context);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(self.count_==self.pending_.size()){self.overflow_=true;return;}
        self.pending_[self.count_++]=event;
#else
        if(self.pending_valid_){self.overflow_=true;return;}
        self.pending_=event;self.pending_valid_=true;
#endif
    }
public:
    explicit TechnologyToolEvidence(const std::string& prefix):out_(prefix+".technology-tool-work.csv"){
        out_.exceptions(std::ios::badbit|std::ios::failbit);
        out_<<"tick,actor_id,community_id,tile,technology,retained_level,knowledge,work_before,work_after,stone_before,stone_after,durability_before,durability_after,mechanic\n";
        if(technology_effects::tool_sink)throw std::runtime_error("technology observer already installed");
        technology_effects::tool_context=this;technology_effects::tool_sink=collect;
    }
    TechnologyToolEvidence(const TechnologyToolEvidence&)=delete;
    TechnologyToolEvidence& operator=(const TechnologyToolEvidence&)=delete;
    ~TechnologyToolEvidence(){technology_effects::tool_sink=nullptr;technology_effects::tool_context=nullptr;}
    void drain(){
        if(overflow_)throw std::runtime_error("technology tool evidence overflow");
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        for(std::size_t i=0;i<count_;++i){
        const auto& e=pending_[i];
#else
        if(!pending_valid_)return;
        const auto& e=pending_;
#endif
        out_<<e.tick<<','<<e.actor<<','<<e.community<<','<<e.tile<<",stone_tools,"
            <<e.level<<','<<unsigned(e.knowledge)<<','<<e.work_before<<','<<e.work_after
            <<','<<e.stone_before<<','<<e.stone_after<<','<<e.durability_before
            <<','<<e.durability_after<<",deterministic_transaction\n";
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        }
        count_=0;
#else
        pending_valid_=false;
#endif
    }
    void flush(){drain();out_.flush();}
};
}
