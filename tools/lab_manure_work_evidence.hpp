#pragma once
#include "lab_evidence_file.hpp"
#include "../core/manure_paid_work.hpp"
#include <fstream>
#include <stdexcept>
#include <string>
namespace genesis::lab {
class ManureWorkEvidence {
    std::array<manure::paid::Receipt,manure::cargo::slots> pending_{};
    unsigned count_{},drop_count_{};
    std::array<manure::CargoDrop,manure::cargo::slots> drops_{};
    bool fault_{};
    EvidenceFile out_,drop_out_;
    static void collect_drop(void* context,const manure::CargoDrop& r) noexcept {
        auto& self=*static_cast<ManureWorkEvidence*>(context);
        if(self.drop_count_>=self.drops_.size()){self.fault_=true;return;}
        self.drops_[self.drop_count_++]=r;
    }
    static void collect(void* context,const manure::paid::Receipt& r) noexcept {
        auto& self=*static_cast<ManureWorkEvidence*>(context);
        if(self.count_>=self.pending_.size()){self.fault_=true;return;}
        self.pending_[self.count_++]=r;
    }
    void stock(const manure::paid::Stock& s){
        out_<<','<<s.stored<<','<<s.carried<<','<<s.burden<<','<<s.recovered<<','<<s.applied<<','<<s.fertility;
    }
public:
    explicit ManureWorkEvidence(const std::string& prefix):out_(prefix+".manure-work.csv"),drop_out_(prefix+".manure-drops.csv"){
        if(manure::paid::sink||manure::drop_sink)throw std::runtime_error("manure observer already installed");
        out_.exceptions(std::ios::badbit|std::ios::failbit);
        drop_out_.exceptions(std::ios::badbit|std::ios::failbit);
        drop_out_<<"tick,actor_id,tile,units,burden_before,burden_after,lost_before,lost_after\n";
        out_<<"tick,actor_id,role_id,community_id,retained_level,tile,task,"
              "stored_before,carried_before,burden_before,recovered_before,applied_before,fertility_before,"
              "stored_after,carried_after,burden_after,recovered_after,applied_after,fertility_after\n";
        manure::paid::context=this;manure::paid::sink=collect;
        manure::drop_context=this;manure::drop_sink=collect_drop;
    }
    ManureWorkEvidence(const ManureWorkEvidence&)=delete;
    ManureWorkEvidence& operator=(const ManureWorkEvidence&)=delete;
    ~ManureWorkEvidence(){manure::paid::sink=nullptr;manure::paid::context=nullptr;
        manure::drop_sink=nullptr;manure::drop_context=nullptr;}
    void drain(std::uint64_t tick){
        if(fault_)throw std::runtime_error("duplicate manure work");
        for(unsigned i=0;i<count_;++i){
        const auto& r=pending_[i];
        if(r.tick!=tick||r.actor<3||!r.community||!r.level||r.level>5||
           r.tile>=std::size_t(width)*height||r.task<1||r.task>3)
            throw std::runtime_error("invalid manure work receipt");
        out_<<r.tick<<','<<r.actor<<",5,"<<r.community<<','<<r.level<<','<<r.tile<<','<<r.task;
        stock(r.before);stock(r.after);out_<<'\n';
        }
        count_=0;
        for(unsigned i=0;i<drop_count_;++i){
            const auto& d=drops_[i];
            if(d.tick!=tick||d.actor<3||d.tile>=std::size_t(width)*height||
               !d.units||d.units>manure::carry_capacity||
               d.burden_after<d.burden_before||d.burden_after-d.burden_before!=d.units||
               d.lost_after<d.lost_before||d.lost_after-d.lost_before!=d.units||
               (i&&(d.actor<=drops_[i-1].actor||d.lost_before!=drops_[i-1].lost_after)))
                throw std::runtime_error("invalid fertilizer death-drop receipt");
            drop_out_<<d.tick<<','<<d.actor<<','<<d.tile<<','<<d.units<<','
                     <<d.burden_before<<','<<d.burden_after<<','<<d.lost_before<<','<<d.lost_after<<'\n';
        }
        drop_count_=0;
    }
    void flush(){out_.flush();drop_out_.flush();}
};
}
