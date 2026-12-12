#pragma once
#include "lab_evidence_file.hpp"
#include "../core/local_conflict_runtime.hpp"
#include <fstream>
#include <stdexcept>
#include <string>

namespace genesis::lab {
class ConflictPulseEvidence {
    EvidenceFile out_;
public:
    explicit ConflictPulseEvidence(const std::string& prefix):out_(prefix+".conflict-pulses.csv"){
        out_.exceptions(std::ios::badbit|std::ios::failbit);
        out_<<"tick,pre_eligible,pre_contested_tiles,pre_contested_claimants,late_pairs,late_claimants\n";
    }
    void drain(std::uint64_t tick,local_conflict::observation::Pulse& pulse){
        if(tick%local_conflict::observation::interval){
            if(pulse.tick)throw std::runtime_error("Unexpected conflict pulse observation");
            return;
        }
        if(!tick||pulse.tick!=tick||!pulse.completed)
            throw std::runtime_error("Missing paired conflict pulse observation");
        if(!local_conflict::observation::valid_counts(pulse))
            throw std::runtime_error("Impossible conflict pulse counts");
        out_<<pulse.tick<<','<<pulse.eligible<<','<<pulse.contested_tiles<<','
            <<pulse.contested_claimants<<','<<pulse.late_pairs<<','<<pulse.late_claimants<<'\n';
        pulse={};
    }
    void flush(){out_.flush();}
};
}
