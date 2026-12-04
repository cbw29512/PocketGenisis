#pragma once
#include "../core/annual_family_evidence.hpp"
#include "../core/world.hpp"
#include <array>
#include <fstream>
#include <stdexcept>
#include <string>

namespace genesis::lab {
// All I/O happens outside the authoritative noexcept tick. Bounded
// host-only scratch, no allocation or file writes in the decision path.
class FamilyEvidence {
    static constexpr std::size_t capacity=descendant_capacity+1;
    std::array<annual_family::RollEvidence,capacity> pending_{};
    std::size_t count_{};
    bool overflow_{};
    std::ofstream out_;
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
    std::array<annual_family::RejectionEvidence,capacity> rejections_{};
    std::size_t rejected_{};
    std::ofstream rejection_out_;
    static void collect_rejection(void* context,const annual_family::RejectionEvidence& event) noexcept {
        auto& self=*static_cast<FamilyEvidence*>(context);
        if(self.rejected_==capacity){self.overflow_=true;return;}
        self.rejections_[self.rejected_++]=event;
    }
#endif
    static void collect(void* context,const annual_family::RollEvidence& event) noexcept {
        auto& self=*static_cast<FamilyEvidence*>(context);
        if(self.count_==capacity){self.overflow_=true;return;}
        self.pending_[self.count_++]=event;
    }
public:
    static constexpr const char* header=
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
        "tick,year,initiator_id,partner_id,kind,base_winning_faces,fertility_bps,health_bps,nutrition_odds_bps,motivation_bps,winning_faces,total_faces,roll_zero_based,success\n";
#else
        "tick,year,initiator_id,partner_id,kind,base_winning_faces,fertility_bps,winning_faces,total_faces,roll_zero_based,success\n";
#endif
    static void write(std::ostream& out,const annual_family::RollEvidence& e){
        out<<e.tick<<','<<e.year<<','<<e.initiator<<','<<e.partner<<','
           <<(e.founder_bridge?"founder_bridge":"mortal_annual")<<','
           <<e.base_faces<<','<<e.fertility_bps<<','
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
           <<e.health_bps<<','<<e.nutrition_odds_bps<<','<<e.motivation_bps<<','
#endif
           <<e.winning_faces<<','<<e.total_faces<<','<<e.roll<<','<<unsigned(e.success)<<'\n';
    }
    explicit FamilyEvidence(const std::string& prefix):out_(prefix+".conception-rolls.csv")
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
        ,rejection_out_(prefix+".conception-rejections.csv")
#endif
    {
        out_.exceptions(std::ios::badbit|std::ios::failbit);
        out_<<header;out_.flush();
        if(annual_family::roll_sink)throw std::runtime_error("family observer already installed");
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
        if(annual_family::rejection_sink)throw std::runtime_error("family rejection observer already installed");
        rejection_out_.exceptions(std::ios::badbit|std::ios::failbit);
        rejection_out_<<"tick,year,initiator_id,reason\n";
        annual_family::rejection_context=this;
        annual_family::rejection_sink=collect_rejection;
#endif
        annual_family::roll_context=this;annual_family::roll_sink=collect;
    }
    FamilyEvidence(const FamilyEvidence&)=delete;
    FamilyEvidence& operator=(const FamilyEvidence&)=delete;
    ~FamilyEvidence(){
        annual_family::roll_sink=nullptr;annual_family::roll_context=nullptr;
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
        annual_family::rejection_sink=nullptr;annual_family::rejection_context=nullptr;
#endif
    }
    void drain(){
        if(overflow_)throw std::runtime_error("family evidence overflow");
        for(std::size_t i=0;i<count_;++i)write(out_,pending_[i]);
        count_=0;
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
        for(std::size_t i=0;i<rejected_;++i){
            const auto& r=rejections_[i];
            rejection_out_<<r.tick<<','<<r.year<<','<<r.initiator<<','
                          <<family_rules::name(r.reason)<<'\n';
        }
        rejected_=0;
#endif
    }
    void flush(){
        drain();out_.flush();
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
        rejection_out_.flush();
#endif
    }
};
}
