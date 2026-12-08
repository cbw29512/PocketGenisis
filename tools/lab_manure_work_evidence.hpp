#pragma once
#include "../core/manure_paid_work.hpp"
#include <fstream>
#include <stdexcept>
#include <string>
namespace genesis::lab {
class ManureWorkEvidence {
    std::array<manure::paid::Receipt,manure::cargo::slots> pending_{};
    unsigned count_{};
    bool fault_{};
    std::ofstream out_;
    static void collect(void* context,const manure::paid::Receipt& r) noexcept {
        auto& self=*static_cast<ManureWorkEvidence*>(context);
        if(self.count_>=self.pending_.size()){self.fault_=true;return;}
        self.pending_[self.count_++]=r;
    }
    void stock(const manure::paid::Stock& s){
        out_<<','<<s.stored<<','<<s.carried<<','<<s.burden<<','<<s.recovered<<','<<s.applied<<','<<s.fertility;
    }
public:
    explicit ManureWorkEvidence(const std::string& prefix):out_(prefix+".manure-work.csv"){
        if(manure::paid::sink)throw std::runtime_error("manure observer already installed");
        out_.exceptions(std::ios::badbit|std::ios::failbit);
        out_<<"tick,actor_id,role_id,community_id,retained_level,tile,task,"
              "stored_before,carried_before,burden_before,recovered_before,applied_before,fertility_before,"
              "stored_after,carried_after,burden_after,recovered_after,applied_after,fertility_after\n";
        manure::paid::context=this;manure::paid::sink=collect;
    }
    ManureWorkEvidence(const ManureWorkEvidence&)=delete;
    ManureWorkEvidence& operator=(const ManureWorkEvidence&)=delete;
    ~ManureWorkEvidence(){manure::paid::sink=nullptr;manure::paid::context=nullptr;}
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
    }
    void flush(){out_.flush();}
};
}
