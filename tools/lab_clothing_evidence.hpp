#pragma once
#include "lab_evidence_file.hpp"
#include "../core/clothing_runtime.hpp"
#include "../core/military_production.hpp"
#include <fstream>
#include <stdexcept>
#include <string>
namespace genesis::lab {
class ClothingEvidence {
    std::array<clothing::runtime::Receipt,hides::slots> pending_{};
    unsigned count_{};
    bool fault_{};
    std::uint64_t made_{},crafted_{},repairs_{},restored_{};
    EvidenceFile out_,tools_,stocks_,equipment_;
    military::production::Receipt production_{};
    std::uint64_t equipment_made_{};
    static void collect_production(void* context,const military::production::Receipt& r) noexcept {
        auto& self=*static_cast<ClothingEvidence*>(context);
        if(self.production_.asset){self.fault_=true;return;}
        self.production_=r;
    }
    static void collect(void* context,const clothing::runtime::Receipt& r) noexcept {
        auto& self=*static_cast<ClothingEvidence*>(context);
        if(self.count_>=self.pending_.size()){self.fault_=true;return;}
        self.pending_[self.count_++]=r;
    }
public:
    ClothingEvidence(const std::string& prefix,const hides::Store& s):
        made_(s.garments_made),crafted_(s.tools.crafted),repairs_(s.tools.repairs),restored_(s.tools.restored),out_(prefix+".clothing-work.csv"),
        tools_(prefix+".material-tools.csv"),stocks_(prefix+".material-tool-stocks.csv"),
        equipment_(prefix+".equipment-production.csv"),equipment_made_(s.equipment_made){
        if(clothing::runtime::sink||military::production::sink)throw std::runtime_error("duplicate clothing observer");
        for(auto* stream:{&out_,&tools_,&stocks_,&equipment_})stream->exceptions(std::ios::badbit|std::ios::failbit);
        out_<<"tick,actor_id,community_id,tile,stone_before,stone_after,made_total,personal_made,recipient_id,recipient_received,market_building_id\n";
        tools_<<"tick,actor_id,community_id,tile,kind,stone_before,stone_after,tool_before,tool_after\n";
        stocks_<<"tick,kind,tile,remaining,crafted,used,repairs,restored\n";
        equipment_<<"tick,actor_id,community_id,organization_id,asset_id,manufactured_total,tile,prepared_before,binding_before,tool_before,tool_after,equipment_kind\n";
        clothing::runtime::context=this;clothing::runtime::sink=collect;
        military::production::context=this;military::production::sink=collect_production;
    }
    ClothingEvidence(const ClothingEvidence&)=delete;
    ClothingEvidence& operator=(const ClothingEvidence&)=delete;
    ~ClothingEvidence(){clothing::runtime::sink=nullptr;clothing::runtime::context=nullptr;
        military::production::sink=nullptr;military::production::context=nullptr;}
    void drain(const hides::Store& s,std::uint64_t tick,const military::equipment::Book* gear=nullptr){
        if(fault_)throw std::runtime_error("unreconciled material tool work");
        for(unsigned i=0;i<count_;++i){
            const auto& r=pending_[i];
            if(r.tick!=tick||r.actor<3||!r.community||r.tile>=std::size_t(width)*height)
                throw std::runtime_error("invalid material tool identity");
            if(r.craft){
                if(r.personal||r.recipient||r.received||r.made!=made_||!r.stone_before||
                   r.stone_before-1!=r.stone_after||r.tool_before||
                   r.tool_after!=construction::tools::durability)
                    throw std::runtime_error("invalid implement craft");
                ++crafted_;
            }else if(r.repair){
                if(r.personal||r.recipient||r.received||r.market||r.made!=made_||!r.stone_before||
                   r.stone_before-1!=r.stone_after||r.tool_before!=1||
                   r.tool_after!=construction::tools::durability)
                    throw std::runtime_error("invalid implement repair");
                ++repairs_;restored_+=r.tool_after-r.tool_before;
            }else{
                if(!r.personal||r.recipient<3||!r.received||r.made!=made_+1||
                   r.stone_before!=r.stone_after||!r.tool_before||
                   r.tool_before>construction::tools::durability||r.tool_before-1!=r.tool_after)
                    throw std::runtime_error("invalid clothing assembly");
                ++made_;
                out_<<r.tick<<','<<r.actor<<','<<r.community<<','<<r.tile<<','<<r.stone_before<<','
                    <<r.stone_after<<','<<r.made<<','<<r.personal<<','<<r.recipient<<','<<r.received<<','<<r.market<<'\n';
            }
            tools_<<r.tick<<','<<r.actor<<','<<r.community<<','<<r.tile<<','<<(r.craft?"craft":r.repair?"repair":"use")<<','
                  <<r.stone_before<<','<<r.stone_after<<','<<r.tool_before<<','<<r.tool_after<<'\n';
        }
        if(production_.asset){
            const auto& r=production_;
            if(r.tick!=tick||r.actor<3||!r.community||!r.organization||
               r.manufactured!=equipment_made_+1||r.tile>=std::size_t(width)*height||
               !r.prepared_before||!r.binding_before||!r.tool_before||r.tool_before-1!=r.tool_after||
               !gear||gear->manufactured!=r.manufactured||gear->count>gear->assets.size()||
               !gear->count||gear->assets[gear->count-1].id!=r.asset||
               gear->assets[gear->count-1].producer!=r.actor||gear->assets[gear->count-1].production_community!=r.community||
               gear->assets[gear->count-1].kind!=r.kind||
               (r.kind!=military::equipment::Kind::basic&&r.kind!=military::equipment::Kind::protective))
                throw std::runtime_error("invalid protective production evidence");
            equipment_<<r.tick<<','<<r.actor<<','<<r.community<<','<<r.organization<<','<<r.asset<<','
                      <<r.manufactured<<','<<r.tile<<','<<r.prepared_before<<','<<r.binding_before<<','
                      <<r.tool_before<<','<<r.tool_after<<','<<unsigned(r.kind)<<'\n';
            ++equipment_made_;production_={};
        }
        if(s.equipment_made!=equipment_made_||(gear&&gear->manufactured!=equipment_made_)||
           s.garments_made!=made_||s.tools.used!=made_+equipment_made_||s.tools.crafted!=crafted_||s.tools.repairs!=repairs_||s.tools.restored!=restored_)
            throw std::runtime_error("material tool receipts disagree with ledger");
        count_=0;
    }
    void snapshot(const hides::Store& s,std::uint64_t tick){
        if(!material_tools::valid(s.tools)||s.tools.used!=s.garments_made+s.equipment_made)
            throw std::runtime_error("invalid implement inventory");
        stocks_<<tick<<",boundary,0,0,"<<s.tools.crafted<<','<<s.tools.used<<','<<s.tools.repairs<<','<<s.tools.restored<<'\n';
        for(unsigned tile=0;tile<material_tools::slots;++tile)
            if(s.tools.remaining[tile])
                stocks_<<tick<<",stock,"<<tile<<','<<unsigned(s.tools.remaining[tile])<<",0,0,0,0\n";
    }
    void flush(){out_.flush();tools_.flush();stocks_.flush();equipment_.flush();}
};
}
