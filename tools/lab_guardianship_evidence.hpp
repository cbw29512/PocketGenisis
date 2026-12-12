#pragma once
#include "lab_evidence_file.hpp"

#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "../core/care.hpp"
#include <array>
#include <fstream>
#include <stdexcept>
#include <string>

namespace genesis::lab {
// At most one successful need transaction per child per tick. Overflow
// aborts publication rather than silently dropping a committed relationship.
class GuardianshipEvidence {
    std::array<guardianship_evidence::Receipt,descendant_capacity> pending_{};
    std::size_t count_{};
    bool overflow_{};
    EvidenceFile out_;

    static void collect(void* ctx,const guardianship_evidence::Receipt& row) noexcept {
        auto& self=*static_cast<GuardianshipEvidence*>(ctx);
        if(self.count_==self.pending_.size()){self.overflow_=true;return;}
        self.pending_[self.count_++]=row;
    }
public:
    explicit GuardianshipEvidence(const std::string& prefix):out_(prefix+".guardianship.csv") {
        if(guardianship_evidence::sink)
            throw std::runtime_error("guardianship observer already installed");
        out_.exceptions(std::ios::failbit|std::ios::badbit);
        out_<<"tick,child_id,previous_guardian_id,guardian_id,care\n";
        guardianship_evidence::context=this;
        guardianship_evidence::sink=collect;
    }
    GuardianshipEvidence(const GuardianshipEvidence&)=delete;
    GuardianshipEvidence& operator=(const GuardianshipEvidence&)=delete;
    ~GuardianshipEvidence(){guardianship_evidence::sink=nullptr;guardianship_evidence::context=nullptr;}

    void drain() {
        if(overflow_)throw std::runtime_error("guardianship receipt overflow");
        for(std::size_t i=0;i<count_;++i) {
            const auto& row=pending_[i];
            if(row.child<3||!row.guardian||row.guardian==row.child||row.previous==row.child||
               row.previous==row.guardian||(row.care!=Action::eat&&row.care!=Action::drink))
                throw std::runtime_error("invalid guardianship receipt");
            out_<<row.tick<<','<<row.child<<','<<row.previous<<','<<row.guardian<<','
                <<(row.care==Action::eat?"food":"water")<<'\n';
        }
        count_=0;
    }
    void flush(){drain();out_.flush();}
};
}
#endif
