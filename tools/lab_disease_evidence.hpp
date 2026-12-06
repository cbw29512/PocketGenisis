#pragma once
#include "../core/disease.hpp"
#include <array>
#include <fstream>
#include <stdexcept>
#include <string>

namespace genesis::lab {
// One evidence writer per isolated lab process. No memory allocation or
// file writes in the authoritative noexcept disease phase.
class DiseaseEvidence {
    static constexpr std::size_t capacity=disease_count*(descendant_capacity+3);
    std::array<DiseaseEvent,capacity> pending_{};
    std::size_t count_{};
    bool overflow_{};
    std::ofstream out_;
    // At most one citizen roll per strain and two environmental rolls per pulse.
    static constexpr std::size_t roll_capacity=disease_count*(descendant_capacity+4);
    std::array<DiseaseRollEvidence,roll_capacity> rolls_{};
    std::size_t roll_count_{};
    std::ofstream roll_out_;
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
        }
        throw std::runtime_error("unknown disease event");
    }
public:
    explicit DiseaseEvidence(const std::string& prefix):out_(prefix+".disease.csv"),
        roll_out_(prefix+".disease-rolls.csv"){
        roll_out_.exceptions(std::ios::badbit|std::ios::failbit);
        roll_out_<<"tick,pixel_id,strain,roll_kind,winning_faces,total_faces,success,drawn,skip_reason,base_winning_faces,exposure_modifier_percent,roll\n";
        roll_out_.flush();
        out_.exceptions(std::ios::badbit|std::ios::failbit);
        out_<<"tick,pixel_id,strain,event,x,y,immunity_pulses,infectious_contacts,health\n";
        out_.flush();
        if(disease_sink||disease_roll_sink)throw std::runtime_error("disease observer already installed");
        disease_sink_context=this;disease_sink=collect;
        disease_roll_sink_context=this;disease_roll_sink=collect_roll;
    }
    DiseaseEvidence(const DiseaseEvidence&)=delete;
    DiseaseEvidence& operator=(const DiseaseEvidence&)=delete;
    ~DiseaseEvidence(){
        disease_sink=nullptr;disease_sink_context=nullptr;
        disease_roll_sink=nullptr;disease_roll_sink_context=nullptr;
    }
    void drain(){
        if(overflow_)throw std::runtime_error("disease evidence overflow");
        for(std::size_t i=0;i<count_;++i){
            const auto& e=pending_[i];
            out_<<e.tick<<','<<e.id<<','<<e.strain<<','<<name(e.kind)<<','
                <<e.x<<','<<e.y<<','<<e.immunity<<','<<e.contacts<<','<<e.health<<'\n';
        }
        count_=0;
        for(std::size_t i=0;i<roll_count_;++i){
            const auto& r=rolls_[i];
            roll_out_<<r.tick<<','<<r.id<<','<<r.strain<<','<<roll_name(r.kind)<<',';
            if(r.skip==DiseaseSkipReason::none)
                roll_out_<<r.chance<<",10000,"<<(r.success?1:0)<<",1,,"<<r.base_chance<<','<<r.modifier_percent<<','<<r.roll<<'\n';
            else roll_out_<<",,,0,"<<skip_name(r.skip)<<",,,\n";
        }
        roll_count_=0;
    }
    void flush(){drain();out_.flush();roll_out_.flush();}
};
} // namespace genesis::lab
