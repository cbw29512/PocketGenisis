#pragma once
#include "lab_evidence_file.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "../core/housing_occupancy.hpp"
#include <fstream>
#include <stdexcept>
#include <string>

namespace genesis::lab {
class ResidenceEvidence {
    using Receipt=housing::residence_evidence::Receipt;
    using Event=housing::residence_evidence::Event;
    // One reconciliation can release and reassign every physical bed.
    std::array<Receipt,2*construction::site_count*housing::beds_per_hut> pending_{};
    std::size_t count_{};
    bool overflow_{};
    EvidenceFile out_;
    static void collect(void* ctx,const Receipt& row) noexcept {
        auto& self=*static_cast<ResidenceEvidence*>(ctx);
        if(self.count_==self.pending_.size()){self.overflow_=true;return;}
        self.pending_[self.count_++]=row;
    }
    static const char* name(Event e) {
        switch(e){case Event::admitted:return "admitted";case Event::absence:return "absence";
            case Event::unusable:return "unusable";case Event::death:return "death";}
        throw std::runtime_error("unknown residence transition");
    }
public:
    explicit ResidenceEvidence(const std::string& prefix):out_(prefix+".residence.csv") {
        if(housing::residence_evidence::sink)throw std::runtime_error("residence observer already installed");
        out_.exceptions(std::ios::failbit|std::ios::badbit);
        out_<<"tick,pixel_id,site_slot,since_tick,event\n";
        housing::residence_evidence::context=this;
        housing::residence_evidence::sink=collect;
    }
    ResidenceEvidence(const ResidenceEvidence&)=delete;
    ResidenceEvidence& operator=(const ResidenceEvidence&)=delete;
    ~ResidenceEvidence(){housing::residence_evidence::sink=nullptr;housing::residence_evidence::context=nullptr;}
    void drain() {
        if(overflow_)throw std::runtime_error("residence evidence overflow");
        for(std::size_t i=0;i<count_;++i) {
            const auto& row=pending_[i];
            if(!row.pixel||!row.since||row.since>row.tick||row.site>=construction::site_count||
               construction::kind_at(row.site)!=construction::hut||
               (row.event==Event::admitted&&row.since!=row.tick))
                throw std::runtime_error("invalid residence event");
            out_<<row.tick<<','<<row.pixel<<','<<row.site<<','<<row.since<<','<<name(row.event)<<'\n';
        }
        count_=0;
    }
    void flush(){drain();out_.flush();}
};
}
#endif
