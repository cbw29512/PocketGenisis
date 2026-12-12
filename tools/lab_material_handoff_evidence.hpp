#pragma once
#include "lab_evidence_file.hpp"
#include "../core/material_handoff.hpp"
#include <fstream>
#include <stdexcept>
#include <string>
namespace genesis::lab {
class MaterialHandoffEvidence {
    std::array<material_handoff::Receipt,hides::slots> pending_{};
    unsigned count_{};
    bool fault_{};
    EvidenceFile work_,locations_;
    static void collect(void* ctx,const material_handoff::Receipt& r) noexcept {
        auto& self=*static_cast<MaterialHandoffEvidence*>(ctx);
        if(self.count_>=self.pending_.size()){self.fault_=true;return;}
        self.pending_[self.count_++]=r;
    }
public:
    explicit MaterialHandoffEvidence(const std::string& prefix):
        work_(prefix+".material-handoffs.csv"),locations_(prefix+".material-locations.csv"){
        if(material_handoff::sink)throw std::runtime_error("duplicate material handoff observer");
        for(auto* out:{&work_,&locations_})out->exceptions(std::ios::badbit|std::ios::failbit);
        work_<<"tick,actor_id,community_id,recipient_id,kind,source,destination,source_before,source_after,goal,destination_before\n";
        locations_<<"tick,kind,tile,prepared,cordage\n";
        material_handoff::context=this;material_handoff::sink=collect;
    }
    MaterialHandoffEvidence(const MaterialHandoffEvidence&)=delete;
    MaterialHandoffEvidence& operator=(const MaterialHandoffEvidence&)=delete;
    ~MaterialHandoffEvidence(){material_handoff::sink=nullptr;material_handoff::context=nullptr;}
    void drain(std::uint64_t tick){
        if(fault_)throw std::runtime_error("material handoff overflow");
        for(unsigned i=0;i<count_;++i){
            const auto& r=pending_[i];
            if(r.tick!=tick||r.actor<3||!r.community||r.recipient<3||r.kind<1||r.kind>2||
               r.source>=unsigned(width)*height||r.destination>=unsigned(width)*height||
               !construction::channel_adjacent(r.source,r.destination)||r.source==r.destination||
               !r.before||r.after!=r.before-1||r.goal>=unsigned(width)*height||
               r.goal==r.source||r.destination_before>=UINT16_MAX||
               (r.destination==r.goal&&r.destination_before))throw std::runtime_error("invalid material handoff");
            work_<<r.tick<<','<<r.actor<<','<<r.community<<','<<r.recipient<<','<<r.kind<<','
                 <<r.source<<','<<r.destination<<','<<r.before<<','<<r.after<<','<<r.goal<<','<<r.destination_before<<'\n';
        }
        count_=0;
    }
    void snapshot(const hides::Store& s,std::uint64_t tick){
        if(!hides::valid(s,tick))throw std::runtime_error("invalid local material ledger");
        locations_<<tick<<",boundary,0,0,0\n";
        unsigned h=0,b=0;
        while(h<s.prepared_count||b<s.bindings.count){
            const auto tile=std::min(h<s.prepared_count?unsigned(s.prepared[h].tile):unsigned(width)*height,
                b<s.bindings.count?unsigned(s.bindings.lots[b].tile):unsigned(width)*height);
            const auto prepared=h<s.prepared_count&&s.prepared[h].tile==tile?s.prepared[h++].units:0;
            const auto cordage=b<s.bindings.count&&s.bindings.lots[b].tile==tile?s.bindings.lots[b++].units:0;
            locations_<<tick<<",stock,"<<tile<<','<<prepared<<','<<cordage<<'\n';
        }
    }
    void flush(){work_.flush();locations_.flush();}
};
}
