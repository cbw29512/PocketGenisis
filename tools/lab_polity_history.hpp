#pragma once
#include "lab_evidence_file.hpp"
#include "../core/polity_membership.hpp"
#include <fstream>
#include <stdexcept>
#include <string>

namespace genesis::lab {
// A bounded previous census is evidence scratch, not checkpoint state.
// Persist complete frames only on actual changes and committed snapshots.
// The initial frame of each segment is re-derived from the restored world.
class PolityHistory {
    EvidenceFile out_;
    polity::Census previous_{};
    bool initialized_{};
public:
    void open(const std::string& prefix){
        out_.open(prefix+".polity-membership.csv");
        out_.exceptions(std::ios::badbit|std::ios::failbit);
        out_<<"tick,event,pixel_id,polity_id,polity_anchor_id,polity_source\n";
    }
    void observe(const integrated::State& s,bool boundary){
        const auto next=polity::census(s.world,s.sites,s.farms,s.residences);
        if(!boundary&&(!initialized_||next==previous_))return;
        const auto kind=boundary?"boundary":"change";
        // Zero-ID marker makes empty affiliation sets observable.
        out_<<s.world.tick<<','<<kind<<",0,0,0,0\n";
        for(const auto& member:next){
            if(!member.id)break;
            const auto& m=member.affiliation;
            out_<<s.world.tick<<','<<kind<<','<<member.id<<','<<m.polity
                <<','<<m.anchor<<','<<unsigned(m.source)<<'\n';
        }
        previous_=next;initialized_=true;
        if(boundary)out_.flush();
    }
};
}
