#pragma once
#include "lab_evidence_file.hpp"
#include "../core/predator_runtime.hpp"
#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>
namespace genesis::lab {
class PredatorEvidence {
    std::unique_ptr<hazards::runtime::Receipt[]> pending_=
        std::make_unique<hazards::runtime::Receipt[]>(descendant_capacity);
    std::size_t count_{};
    EvidenceFile out_;
    static bool collect(void* context,const hazards::runtime::Receipt& r) noexcept {
        auto& self=*static_cast<PredatorEvidence*>(context);
        if(self.count_==descendant_capacity)return false;
        self.pending_[self.count_++]=r;return true;
    }
public:
    explicit PredatorEvidence(const std::string& prefix):out_(prefix+".wildlife-encounters.csv"){
        if(hazards::runtime::sink)throw std::runtime_error("predator observer already installed");
        out_.exceptions(std::ios::badbit|std::ios::failbit);
        out_<<"tick,pixel_id,event_id,x,y,health_before,health_after,risk";
        for(unsigned k=0;k<wildlife::species_count;++k)out_<<",animals_"<<k;
        out_<<",gate,winning_faces,species_ticket,category_roll,species,encounter_kind,attack_roll,escape_roll,damage_roll,attack_threshold_bp,escape_threshold_bp,damage,outcome,injury_severity"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            ",severity_roll,detail_roll"
#endif
            "\n";
        hazards::runtime::context=this;hazards::runtime::sink=collect;
    }
    PredatorEvidence(const PredatorEvidence&)=delete;
    PredatorEvidence& operator=(const PredatorEvidence&)=delete;
    ~PredatorEvidence(){hazards::runtime::sink=nullptr;hazards::runtime::context=nullptr;}
    void drain(){
        for(std::size_t i=0;i<count_;++i){
            const auto& r=pending_[i];
            if(!r.tick||r.pixel<3||!r.event||r.x>=width||r.y>=height||
               r.health_after>r.health_before||r.health_before-r.health_after!=r.applied_damage||
               !r.winning||r.gate>=1000)
                throw std::runtime_error("invalid wildlife encounter receipt");
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            const bool hit=r.applied_damage!=0;
            const event_magnitude::Damage magnitude{r.severity_roll,r.detail_roll};
            if(!event_magnitude::valid(r.severity_roll,hit)||
               (hit?(!magnitude.valid()||magnitude.coordinate()!=r.damage||
                     r.severity()!=r.severity_roll):r.detail_roll||r.damage!=1000))
                throw std::runtime_error("invalid predator magnitude receipt");
#endif
            out_<<r.tick<<','<<r.pixel<<','<<r.event<<','<<r.x<<','<<r.y<<','<<r.health_before<<','<<r.health_after<<','<<r.risk;
            for(auto n:r.animals)out_<<','<<n;
            out_<<','<<r.gate<<','<<r.winning<<','<<r.ticket<<','<<r.category<<','<<r.species
                <<','<<r.encounter_kind<<','<<r.attack<<','<<r.escape<<','<<r.damage
                <<','<<r.attack_threshold_bp<<','<<r.escape_threshold_bp<<','<<r.applied_damage<<','<<r.outcome<<','<<r.severity()
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                <<','<<r.severity_roll<<','<<r.detail_roll
#endif
                <<'\n';
        }
        count_=0;
    }
    void flush(){drain();out_.flush();}
};
}
