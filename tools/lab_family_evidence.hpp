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
    static void collect(void* context,const annual_family::RollEvidence& event) noexcept {
        auto& self=*static_cast<FamilyEvidence*>(context);
        if(self.count_==capacity){self.overflow_=true;return;}
        self.pending_[self.count_++]=event;
    }
public:
    static constexpr const char* header="tick,year,initiator_id,partner_id,kind,base_winning_faces,fertility_bps,winning_faces,total_faces,roll_zero_based,success\n";
    static void write(std::ostream& out,const annual_family::RollEvidence& e){
        out<<e.tick<<','<<e.year<<','<<e.initiator<<','<<e.partner<<','
           <<(e.founder_bridge?"founder_bridge":"mortal_annual")<<','
           <<e.base_faces<<','<<e.fertility_bps<<','<<e.winning_faces<<','
           <<e.total_faces<<','<<e.roll<<','<<unsigned(e.success)<<'\n';
    }
    explicit FamilyEvidence(const std::string& prefix):out_(prefix+".conception-rolls.csv"){
        out_.exceptions(std::ios::badbit|std::ios::failbit);
        out_<<header;out_.flush();
        if(annual_family::roll_sink)throw std::runtime_error("family observer already installed");
        annual_family::roll_context=this;annual_family::roll_sink=collect;
    }
    FamilyEvidence(const FamilyEvidence&)=delete;
    FamilyEvidence& operator=(const FamilyEvidence&)=delete;
    ~FamilyEvidence(){annual_family::roll_sink=nullptr;annual_family::roll_context=nullptr;}
    void drain(){
        if(overflow_)throw std::runtime_error("family evidence overflow");
        for(std::size_t i=0;i<count_;++i)write(out_,pending_[i]);
        count_=0;
    }
    void flush(){drain();out_.flush();}
};
}
