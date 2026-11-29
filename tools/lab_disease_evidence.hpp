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
    explicit DiseaseEvidence(const std::string& prefix):out_(prefix+".disease.csv"){
        out_.exceptions(std::ios::badbit|std::ios::failbit);
        out_<<"tick,pixel_id,strain,event,x,y,immunity_pulses,infectious_contacts,health\n";
        out_.flush();
        if(disease_sink)throw std::runtime_error("disease observer already installed");
        disease_sink_context=this;disease_sink=collect;
    }
    DiseaseEvidence(const DiseaseEvidence&)=delete;
    DiseaseEvidence& operator=(const DiseaseEvidence&)=delete;
    ~DiseaseEvidence(){disease_sink=nullptr;disease_sink_context=nullptr;}
    void drain(){
        if(overflow_)throw std::runtime_error("disease evidence overflow");
        for(std::size_t i=0;i<count_;++i){
            const auto& e=pending_[i];
            out_<<e.tick<<','<<e.id<<','<<e.strain<<','<<name(e.kind)<<','
                <<e.x<<','<<e.y<<','<<e.immunity<<','<<e.contacts<<','<<e.health<<'\n';
        }
        count_=0;
    }
    void flush(){drain();out_.flush();}
};
} // namespace genesis::lab
