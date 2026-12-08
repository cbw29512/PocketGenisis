#pragma once
#include "../core/cordage_runtime.hpp"
#include <fstream>
#include <stdexcept>
#include <string>
namespace genesis::lab {
class CordageEvidence {
    cordage::runtime::Receipt pending_{};
    bool fault_{};
    std::uint64_t produced_{};
    std::ofstream work_,stocks_;
    static void collect(void* context,const cordage::runtime::Receipt& r) noexcept {
        auto& self=*static_cast<CordageEvidence*>(context);
        if(self.pending_.actor){self.fault_=true;return;}
        self.pending_=r;
    }
public:
    CordageEvidence(const std::string& prefix,const cordage::Store& s):
        produced_(s.produced),work_(prefix+".cordage-work.csv"),stocks_(prefix+".cordage.csv"){
        if(cordage::runtime::sink)throw std::runtime_error("duplicate cordage observer");
        for(auto* out:{&work_,&stocks_})out->exceptions(std::ios::badbit|std::ios::failbit);
        work_<<"tick,actor_id,community_id,tile,biomass_before,biomass_after,produced_total\n";
        stocks_<<"tick,stock,locations,produced_total,consumed_total\n";
        cordage::runtime::context=this;cordage::runtime::sink=collect;
    }
    CordageEvidence(const CordageEvidence&)=delete;
    CordageEvidence& operator=(const CordageEvidence&)=delete;
    ~CordageEvidence(){cordage::runtime::sink=nullptr;cordage::runtime::context=nullptr;}
    void drain(const cordage::Store& s,std::uint64_t tick){
        const auto& r=pending_;
        if(fault_||s.produced<produced_||s.produced-produced_!=unsigned(bool(r.actor)))
            throw std::runtime_error("unreconciled cordage work");
        if(r.actor){
            if(r.tick!=tick||r.actor<3||!r.community||r.tile>=std::size_t(width)*height||
               !r.before||r.before-1!=r.after||r.produced!=s.produced)
                throw std::runtime_error("invalid cordage receipt");
            work_<<r.tick<<','<<r.actor<<','<<r.community<<','<<r.tile<<','<<r.before<<','<<r.after<<','<<r.produced<<'\n';
        }
        produced_=s.produced;pending_={};
    }
    void snapshot(const cordage::Store& s,std::uint64_t tick){
        if(!cordage::valid(s)||s.produced!=produced_)throw std::runtime_error("invalid cordage snapshot");
        std::uint64_t total=0;for(unsigned i=0;i<s.count;++i)total+=s.lots[i].units;
        stocks_<<tick<<','<<total<<','<<s.count<<','<<s.produced<<','<<s.consumed<<'\n';
    }
    void flush(){work_.flush();stocks_.flush();}
};
}
