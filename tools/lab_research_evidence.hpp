#pragma once
#include "lab_evidence_file.hpp"
#include "../core/discovery.hpp"
#include <array>
#include <fstream>
#include <stdexcept>
#include <string>
namespace genesis::lab {
// One receipt per paid progress, start or termination, or one teaching, in a tick. A
// bounded buffer avoids allocations and I/O inside the simulation phase.
class ResearchEvidence {
    std::array<discovery::ResearchReceipt,descendant_capacity+1> pending_{};
    std::size_t count_{};
    bool overflow_{};
    EvidenceFile rolls_;
    static void collect(void* context,const discovery::ResearchReceipt& receipt) noexcept {
        auto& self=*static_cast<ResearchEvidence*>(context);
        if(self.count_==self.pending_.size()){self.overflow_=true;return;}
        self.pending_[self.count_++]=receipt;
    }
public:
    explicit ResearchEvidence(const std::string& prefix):rolls_(prefix+".research-rolls.csv"){
        if(discovery::research_sink)throw std::runtime_error("research observer already installed");
        rolls_.exceptions(std::ios::badbit|std::ios::failbit);
        rolls_<<"tick,pixel_id,teacher_id,community_id,technology,event_kind,work,drawn,admitted,roll_zero_based,faces,winning_faces,baseline_bp,complexity_bp,contributors,level_before,level_after,eligible_population";
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        rolls_<<",teacher_level,teaching_credit_before,teaching_credit_after,teaching_interval";
#endif
        rolls_<<'\n';
        discovery::research_context=this;discovery::research_sink=collect;
    }
    ResearchEvidence(const ResearchEvidence&)=delete;
    ResearchEvidence& operator=(const ResearchEvidence&)=delete;
    ~ResearchEvidence(){discovery::research_sink=nullptr;discovery::research_context=nullptr;}
    template<class Names>void drain(std::ostream& events,const Names& names){
        if(overflow_)throw std::runtime_error("research receipt capacity exceeded");
        for(std::size_t i=0;i<count_;++i){
            const auto& r=pending_[i];
            // Paid progress is an audit row, not a discovery announcement.
            if(r.kind!=discovery::EventKind::none)
                events<<r.tick<<','<<unsigned(r.kind)<<','<<unsigned(r.tech)<<','<<r.actor
                      <<','<<names.display(r.actor)<<','<<discovery::rules.at(r.tech).name<<'\n';
            // Do not imply a skipped or unadmitted check is a measured chance.
            rolls_<<r.tick<<','<<r.actor<<','<<r.teacher_id<<','<<r.community<<','<<unsigned(r.tech)<<','
                  <<unsigned(r.kind)<<','<<r.work<<','<<unsigned(r.drawn)<<','<<unsigned(r.admitted)<<',';
            if(r.drawn)rolls_<<r.roll<<','<<probability::faces;else rolls_<<',';
            rolls_<<',';
            if(r.admitted)rolls_<<r.winning_faces<<','<<r.baseline_bp<<','<<r.complexity_bp
                                <<','<<r.contributors<<','<<r.level_before<<','<<r.level_after<<','<<r.eligible_population;
            else rolls_<<",,,,,,";
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            rolls_<<','<<r.teacher_level<<','<<r.teaching_credit_before<<','<<r.teaching_credit_after<<','<<r.teaching_interval;
#endif
            rolls_<<'\n';
        }
        count_=0;
    }
    void flush(){if(count_||overflow_)throw std::runtime_error("undrained research receipts");rolls_.flush();}
};
}
