#pragma once
#include "lab_evidence_file.hpp"
#include "../core/disease.hpp"
#include <array>
#include <fstream>
#include <stdexcept>
#include <string>

namespace genesis::lab {
// One evidence writer per isolated lab process. No memory allocation or
// file writes in the authoritative noexcept disease phase.
class DiseaseEvidence {
    static constexpr std::size_t capacity=disease_count*(descendant_capacity+3)
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        *2+2*descendant_capacity // Annual roster and at most one extra onset per mortal.
#endif
        ;
    std::array<DiseaseEvent,capacity> pending_{};
    std::size_t count_{};
    bool overflow_{};
    EvidenceFile out_;
    // At most one citizen roll per strain and two environmental rolls per pulse.
    static constexpr std::size_t roll_capacity=disease_count*(descendant_capacity+4)
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        +descendant_capacity // Annual exposure can follow an ordinary draw.
#endif
        ;
    std::array<DiseaseRollEvidence,roll_capacity> rolls_{};
    std::size_t roll_count_{};
    EvidenceFile roll_out_;
#ifdef PG_LAB_WATER_TREATMENT_EXPERIMENT
    std::array<water_treatment::Receipt,live_capacity> treated_{};
    std::size_t treated_count_{};
    EvidenceFile treated_out_;
    static bool collect_treatment(void* context,const water_treatment::Receipt& r) noexcept {
        auto& self=*static_cast<DiseaseEvidence*>(context);
        if(self.treated_count_==self.treated_.size())return false;
        self.treated_[self.treated_count_++]=r;return true;
    }
#endif
    static void collect_roll(void* context,const DiseaseRollEvidence& roll) noexcept {
        auto& self=*static_cast<DiseaseEvidence*>(context);
        if(self.roll_count_==roll_capacity){self.overflow_=true;return;}
        self.rolls_[self.roll_count_++]=roll;
    }
    static const char* roll_name(DiseaseRollKind kind) {
        switch(kind){
        case DiseaseRollKind::introduction_gate:return "introduction_gate";
        case DiseaseRollKind::introduction_exposure:return "introduction_exposure";
        case DiseaseRollKind::contact_exposure:return "contact_exposure";
        case DiseaseRollKind::recovery_immunity:return "recovery_immunity";
        case DiseaseRollKind::pollution_exposure:return "pollution_exposure";
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        case DiseaseRollKind::annual_exposure:return "annual_exposure";
#endif
        }
        throw std::runtime_error("unknown disease roll");
    }
    static const char* skip_name(DiseaseSkipReason reason) {
        switch(reason){
        case DiseaseSkipReason::none:return "";
        case DiseaseSkipReason::protected_citizen:return "protected_citizen";
        case DiseaseSkipReason::dead:return "dead";
        case DiseaseSkipReason::immune:return "immune";
        case DiseaseSkipReason::already_ill:return "already_ill";
        }
        throw std::runtime_error("unknown disease skip reason");
    }
    static void collect(void* context,const DiseaseEvent& event) noexcept {
        auto& self=*static_cast<DiseaseEvidence*>(context);
        if(self.count_==capacity){self.overflow_=true;return;}
        self.pending_[self.count_++]=event;
    }
    static const char* name(DiseaseEventKind kind) {
        switch(kind){
        case DiseaseEventKind::introduction:return "introduction";
        case DiseaseEventKind::transmission:return "transmission";
        case DiseaseEventKind::recovery:return "recovery";
        case DiseaseEventKind::fatal:return "fatal";
        case DiseaseEventKind::immunity_expired:return "immunity_expired";
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        case DiseaseEventKind::damage:return "damage";
        case DiseaseEventKind::annual_candidate:return "annual_candidate";
#endif
        }
        throw std::runtime_error("unknown disease event");
    }
public:
    explicit DiseaseEvidence(const std::string& prefix):out_(prefix+".disease.csv"),
        roll_out_(prefix+".disease-rolls.csv")
#ifdef PG_LAB_WATER_TREATMENT_EXPERIMENT
        ,treated_out_(prefix+".water-treatment.csv")
#endif
        {
        roll_out_.exceptions(std::ios::badbit|std::ios::failbit);
        roll_out_<<"tick,pixel_id,strain,roll_kind,winning_faces,total_faces,success,drawn,skip_reason,base_winning_faces,exposure_modifier_percent,roll"
#ifdef PG_LAB_WATER_TREATMENT_EXPERIMENT
                 <<",prevention_faces"
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                 <<",water_tile,organic_burden,water_before,water_after,resistance,water_source_tick"
#endif
                 <<'\n';
        roll_out_.flush();
        out_.exceptions(std::ios::badbit|std::ios::failbit);
        out_<<"tick,pixel_id,strain,event,x,y,immunity_pulses,infectious_contacts,health"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            ",onset_tick,severity,health_before,hunger,thirst,candidate_illness,candidate_resistance"
#endif
            "\n";
        out_.flush();
        if(disease_sink||disease_roll_sink)throw std::runtime_error("disease observer already installed");
        disease_sink_context=this;disease_sink=collect;
        disease_roll_sink_context=this;disease_roll_sink=collect_roll;
#ifdef PG_LAB_WATER_TREATMENT_EXPERIMENT
        if(water_treatment::sink)throw std::runtime_error("duplicate water treatment observer");
        treated_out_.exceptions(std::ios::badbit|std::ios::failbit);
        treated_out_<<"tick,recipient_id,provider_id,community_id,hearth,level,wood_before,wood_after\n";
        water_treatment::context=this;water_treatment::sink=collect_treatment;
#endif
    }
    DiseaseEvidence(const DiseaseEvidence&)=delete;
    DiseaseEvidence& operator=(const DiseaseEvidence&)=delete;
    ~DiseaseEvidence(){
        disease_sink=nullptr;disease_sink_context=nullptr;
        disease_roll_sink=nullptr;disease_roll_sink_context=nullptr;
#ifdef PG_LAB_WATER_TREATMENT_EXPERIMENT
        water_treatment::sink=nullptr;water_treatment::context=nullptr;
#endif
    }
    void drain(){
        if(overflow_)throw std::runtime_error("disease evidence overflow");
        for(std::size_t i=0;i<count_;++i){
            const auto& e=pending_[i];
            out_<<e.tick<<','<<e.id<<','<<e.strain<<','<<name(e.kind)<<','
                <<e.x<<','<<e.y<<','<<e.immunity<<','<<e.contacts<<','<<e.health
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                <<','<<e.onset<<','<<e.severity<<','<<e.before<<','<<e.hunger<<','<<e.thirst
                <<','<<e.candidate_illness<<','<<e.candidate_resistance
#endif
                <<'\n';
        }
        count_=0;
        for(std::size_t i=0;i<roll_count_;++i){
            const auto& r=rolls_[i];
            roll_out_<<r.tick<<','<<r.id<<','<<r.strain<<','<<roll_name(r.kind)<<',';
            if(r.skip==DiseaseSkipReason::none)
                roll_out_<<r.chance<<",10000,"<<(r.success?1:0)<<",1,,"<<r.base_chance<<','<<r.modifier_percent<<','<<r.roll;
            else roll_out_<<",,,0,"<<skip_name(r.skip)<<",,,";
#ifdef PG_LAB_WATER_TREATMENT_EXPERIMENT
            if(r.skip==DiseaseSkipReason::none)roll_out_<<','<<r.prevention_faces;
            else roll_out_<<',';
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            if(r.kind==DiseaseRollKind::pollution_exposure){
                if(r.skip!=DiseaseSkipReason::none||r.strain!=pollution_exposure::strain||
                   r.drink.actor!=r.id||!r.drink.burden||r.drink.tile>=std::size_t(width)*height||
                   !r.drink.before||r.drink.after!=r.drink.before-1||r.resistance>100||
                   !r.drink.source_tick||r.drink.source_tick>r.tick||
                   r.tick-r.drink.source_tick>=pollution_exposure::interval||
                   r.prevention_faces!=r.drink.prevention)
                    throw std::runtime_error("invalid polluted drink evidence");
                roll_out_<<','<<r.drink.tile<<','<<r.drink.burden<<','<<r.drink.before<<','<<r.drink.after<<','<<r.resistance<<','<<r.drink.source_tick;
            }else if(r.kind==DiseaseRollKind::annual_exposure){
                if(r.skip!=DiseaseSkipReason::none||r.id<3||r.resistance>100||r.prevention_faces)
                    throw std::runtime_error("invalid annual disease exposure");
                // Only resistance belongs to this non-water exposure.
                roll_out_<<",,,,,"<<r.resistance<<',';
            }else roll_out_<<",,,,,,";
#endif
            roll_out_<<'\n';
        }
        roll_count_=0;
#ifdef PG_LAB_WATER_TREATMENT_EXPERIMENT
        for(std::size_t i=0;i<treated_count_;++i){
            const auto& r=treated_[i];
            treated_out_<<r.tick<<','<<r.recipient<<','<<r.provider<<','<<r.community<<','<<r.hearth
                <<','<<r.level<<','<<r.wood_before<<','<<r.wood_after<<'\n';
        }
        treated_count_=0;
#endif
    }
    void flush(){drain();out_.flush();roll_out_.flush();
#ifdef PG_LAB_WATER_TREATMENT_EXPERIMENT
        treated_out_.flush();
#endif
    }
};
} // namespace genesis::lab
