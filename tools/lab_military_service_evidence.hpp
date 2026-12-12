#pragma once
#include "lab_evidence_file.hpp"
#include "../core/world.hpp"
#include "../core/military_service_history.hpp"
#include <fstream>
#include <stdexcept>
#include <vector>

namespace genesis::lab {
// The existing segment writer commits this file with the checkpoint.
// No allocations/I/O can escape the authoritative noexcept tick.
class MilitaryServiceEvidence {
    using Receipt=military::service_history::Receipt;
    std::vector<Receipt> pending_;
    EvidenceFile out_;
    bool failed_{};
    std::uint64_t last_tick_{};
    static void collect(void* context,const Receipt& r) noexcept {
        auto& self=*static_cast<MilitaryServiceEvidence*>(context);
        if(self.failed_)return;
        if(self.pending_.size()>=4*descendant_capacity+8){self.failed_=true;return;}
        try{self.pending_.push_back(r);}catch(...){self.failed_=true;}
    }
public:
    explicit MilitaryServiceEvidence(const std::string& prefix){
        namespace h=military::service_history;
        if(h::sink)throw std::runtime_error("duplicate military history observer");
        out_.exceptions(std::ios::badbit|std::ios::failbit);
        out_.open(prefix+".military-service-events.csv");
        out_<<"tick,pixel_id,event,organization,term,enlisted,ended,grade_before,grade_after,status_before,status_after,command_before,command_after,asset_before,asset_after,chair_id,mandate_tick,training,duty,consent_faces,consent_roll\n";
        h::context=this;h::sink=collect;
    }
    MilitaryServiceEvidence(const MilitaryServiceEvidence&)=delete;
    MilitaryServiceEvidence& operator=(const MilitaryServiceEvidence&)=delete;
    ~MilitaryServiceEvidence(){military::service_history::sink=nullptr;military::service_history::context=nullptr;}
    void drain(){
        namespace h=military::service_history;
        if(failed_)throw std::runtime_error("military service evidence capacity exceeded");
        for(const auto& r:pending_){
            if(!h::valid(r)||r.tick<last_tick_)throw std::runtime_error("invalid military service transition");
            const auto& a=r.before;const auto& b=r.after;
            out_<<r.tick<<','<<r.pixel<<','<<h::name(r.kind)<<','<<b.organization<<','<<b.terms
                <<','<<b.enlisted<<','<<b.ended<<','<<unsigned(a.grade)<<','<<unsigned(b.grade)
                <<','<<unsigned(a.status)<<','<<unsigned(b.status)<<','<<a.command_since<<','<<b.command_since
                <<','<<military::service::current_asset(a)<<','<<military::service::current_asset(b)
                <<','<<b.admission.chair<<','<<b.admission.mandate<<','<<b.training<<','<<b.duty
                <<','<<unsigned(b.admission.faces)<<','<<unsigned(b.admission.roll)<<'\n';
            last_tick_=r.tick;
        }
        pending_.clear();
    }
    void flush(){drain();out_.flush();}
};
}
