#pragma once
#include "../core/clothing_runtime.hpp"
#include <fstream>
#include <stdexcept>
#include <string>
namespace genesis::lab {
class ClothingEvidence {
    std::array<clothing::runtime::Receipt,hides::slots> pending_{};
    unsigned count_{};
    bool fault_{};
    std::uint64_t made_{},crafted_{},repairs_{},restored_{},protective_{};
    std::string prefix_;
    std::ofstream out_,tools_,stocks_,production_;
    static void collect(void* context,const clothing::runtime::Receipt& r) noexcept {
        auto& self=*static_cast<ClothingEvidence*>(context);
        if(self.count_>=self.pending_.size()){self.fault_=true;return;}
        self.pending_[self.count_++]=r;
    }
public:
    ClothingEvidence(const std::string& prefix,const hides::Store& s):
        made_(s.garments_made),crafted_(s.tools.crafted),repairs_(s.tools.repairs),restored_(s.tools.restored),
        protective_(s.protective_attempts),prefix_(prefix),out_(prefix+".clothing-work.csv"),
        tools_(prefix+".material-tools.csv"),stocks_(prefix+".material-tool-stocks.csv"){
        if(clothing::runtime::sink)throw std::runtime_error("duplicate clothing observer");
        for(auto* stream:{&out_,&tools_,&stocks_})stream->exceptions(std::ios::badbit|std::ios::failbit);
        out_<<"tick,actor_id,community_id,tile,stone_before,stone_after,made_total,personal_made,recipient_id,recipient_received,market_building_id\n";
        tools_<<"tick,actor_id,community_id,tile,kind,stone_before,stone_after,tool_before,tool_after\n";
        stocks_<<"tick,kind,tile,remaining,crafted,used,repairs,restored\n";
        clothing::runtime::context=this;clothing::runtime::sink=collect;
    }
    ClothingEvidence(const ClothingEvidence&)=delete;
    ClothingEvidence& operator=(const ClothingEvidence&)=delete;
    ~ClothingEvidence(){clothing::runtime::sink=nullptr;clothing::runtime::context=nullptr;}
    void drain(const hides::Store& s,std::uint64_t tick){
        if(fault_)throw std::runtime_error("unreconciled material tool work");
        for(unsigned i=0;i<count_;++i){
            const auto& r=pending_[i];
            if(r.tick!=tick||r.actor<3||!r.community||r.tile>=std::size_t(width)*height)
                throw std::runtime_error("invalid material tool identity");
            if(r.protective){
                const auto& p=r.production;
                if(r.craft||r.repair||r.personal||r.recipient||r.received||r.market||
                   r.made!=made_||r.stone_before!=r.stone_after||
                   !military::production::valid(p,tick,UINT64_MAX)||
                   p.trial.tick!=tick||p.trial.actor!=r.actor||p.community!=r.community||
                   p.tile!=r.tile||p.tool_before!=r.tool_before||p.tool_after!=r.tool_after)
                    throw std::runtime_error("invalid protective work receipt");
                if(!production_.is_open()){
                    production_.exceptions(std::ios::badbit|std::ios::failbit);
                    production_.open(prefix_+".protective-work.csv");
                    production_<<"tick,actor_id,community_id,tile,organization,asset,faces,roll,loss_roll,paid_before,paid_after,condition,planned_a,planned_b,before_a,before_b,after_a,after_b,tool_before,tool_after,loss_table\n";
                }
                production_<<tick<<','<<r.actor<<','<<r.community<<','<<r.tile<<','
                    <<p.trial.organization<<','<<p.asset<<','<<p.trial.winning_faces<<','
                    <<p.trial.roll<<','<<unsigned(p.trial.loss_roll)<<','<<p.paid_before<<','
                    <<p.paid_after<<','<<p.condition<<','<<p.planned_a<<','<<p.planned_b<<','
                    <<p.before_a<<','<<p.before_b<<','<<p.after_a<<','<<p.after_b<<','
                    <<unsigned(p.tool_before)<<','<<unsigned(p.tool_after)<<',';
                for(unsigned i=0;i<p.loss.size();++i){
                    if(i)production_<<':';
                    production_<<unsigned(p.loss[i]);
                }
                production_<<'\n';++protective_;
            }else if(r.craft){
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
        if(s.garments_made!=made_||s.tools.used<made_||s.tools.used-made_!=protective_||s.protective_attempts!=protective_||s.tools.crafted!=crafted_||s.tools.repairs!=repairs_||s.tools.restored!=restored_)
            throw std::runtime_error("material tool receipts disagree with ledger");
        count_=0;
    }
    void snapshot(const hides::Store& s,std::uint64_t tick){
        if(!material_tools::valid(s.tools)||s.tools.used<s.garments_made||
           s.tools.used-s.garments_made!=s.protective_attempts)
            throw std::runtime_error("invalid implement inventory");
        stocks_<<tick<<",boundary,0,0,"<<s.tools.crafted<<','<<s.tools.used<<','<<s.tools.repairs<<','<<s.tools.restored<<'\n';
        for(unsigned tile=0;tile<material_tools::slots;++tile)
            if(s.tools.remaining[tile])
                stocks_<<tick<<",stock,"<<tile<<','<<unsigned(s.tools.remaining[tile])<<",0,0,0,0\n";
    }
    void flush(){out_.flush();tools_.flush();stocks_.flush();if(production_.is_open())production_.flush();}
};
}
