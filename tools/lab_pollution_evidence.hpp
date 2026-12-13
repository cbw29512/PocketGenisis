#pragma once
#include "lab_evidence_file.hpp"
#include "../core/organic_pollution.hpp"
#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>

namespace genesis::lab {
// One bounded tick buffer, drained only after successful simulation.
// The committed segment manifest owns publication and restart continuity.
class PollutionEvidence {
    static constexpr std::size_t capacity=3*live_capacity+std::size_t(width)*height;
    std::unique_ptr<pollution::Receipt[]> pending_=std::make_unique<pollution::Receipt[]>(capacity);
    std::size_t size_{};
    bool fault_{};
    EvidenceFile out_;
    static void append(void* context,const pollution::Receipt& r) noexcept {
        auto& self=*static_cast<PollutionEvidence*>(context);
        if(self.size_==capacity){self.fault_=true;return;}
        self.pending_[self.size_++]=r;
    }
public:
    PollutionEvidence(const std::string& prefix,const pollution::Ledger& ledger):
        out_(prefix+".pollution.csv"){
        if(pollution::evidence_sink)throw std::runtime_error("pollution evidence already bound");
        out_.exceptions(std::ios::badbit|std::ios::failbit);
        out_<<"tick,sequence,event,tile,burden_before,burden_after,actor_id,water_before,water_after,provider_id,exposure_selected"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            ",water_finder_level,destination_plus_one,waste_handler_level,destination_before,destination_after"
#endif
            "\n";
        pollution::evidence_owner=&ledger;
        pollution::evidence_context=this;pollution::evidence_sink=append;
    }
    PollutionEvidence(const PollutionEvidence&)=delete;
    PollutionEvidence& operator=(const PollutionEvidence&)=delete;
    ~PollutionEvidence(){
        pollution::evidence_sink=nullptr;pollution::evidence_context=nullptr;
        pollution::evidence_owner=nullptr;
    }
    void drain(std::uint64_t tick){
        if(fault_)throw std::runtime_error("pollution evidence tick capacity exceeded");
        for(std::size_t i=0;i<size_;++i){
            const auto& r=pending_[i];
            out_<<tick<<','<<i<<','<<unsigned(r.event)<<','<<r.tile<<','<<r.before
                <<','<<r.after<<','<<r.actor<<','<<r.water_before<<','<<r.water_after<<','<<r.provider<<','<<unsigned(r.selected)
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                <<','<<r.water_finder_level<<','<<r.destination_plus_one<<','<<r.waste_handler_level
                <<','<<r.destination_before<<','<<r.destination_after
#endif
                <<'\n';
        }
        size_=0;
    }
    void flush(){if(size_||fault_)throw std::runtime_error("uncommitted pollution evidence");out_.flush();}
};
}
