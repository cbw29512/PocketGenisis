#pragma once
#include "lab_evidence_file.hpp"
#include "../core/career_support.hpp"
#include <fstream>
#include <stdexcept>
#include <string>
namespace genesis::lab {
class CareerSupportEvidence {
    std::array<career_support::Receipt,live_capacity+construction::site_count+4*construction::store_count> pending_{};
    unsigned count_{};bool fault_{};
    EvidenceFile out_;
    static void collect(void* context,const career_support::Receipt& r) noexcept {
        auto& self=*static_cast<CareerSupportEvidence*>(context);
        if(self.count_>=self.pending_.size()){self.fault_=true;return;}
        self.pending_[self.count_++]=r;
    }
public:
    explicit CareerSupportEvidence(const std::string& prefix):out_(prefix+".career-support.csv"){
        if(career_support::sink)throw std::runtime_error("duplicate career support observer");
        out_.exceptions(std::ios::badbit|std::ios::failbit);
        out_<<"tick,pixel_id,support_site,retired_since,role_id,balance,target,water,chance_bps,event,window_since,withdrawn_start,withdrawn_now,storekeeper_id\n";
        career_support::context=this;career_support::sink=collect;
    }
    ~CareerSupportEvidence(){career_support::sink=nullptr;career_support::context=nullptr;}
    CareerSupportEvidence(const CareerSupportEvidence&)=delete;
    CareerSupportEvidence& operator=(const CareerSupportEvidence&)=delete;
    void drain(std::uint64_t tick){
        if(fault_)throw std::runtime_error("career support evidence overflow");
        for(unsigned i=0;i<count_;++i){
            const auto& r=pending_[i];
            if(r.transition){
                if(r.tick!=tick||r.actor<3||r.actor!=r.manager||!r.site||r.site>=tick||
                   r.retired_since||r.role||r.water||r.chance||r.reentry||r.independent||
                   r.window_since<r.site||r.window_since>tick||r.withdrawn_now<r.withdrawn_start||
                   (r.transition==1?(r.window_since!=tick||r.withdrawn_now!=r.withdrawn_start||
                      !r.balance||r.balance>storage::capacity||!r.target||r.target>storage::capacity):
                      (r.transition!=2||r.balance||r.target)))throw std::runtime_error("invalid support window transition");
                out_<<r.tick<<','<<r.actor<<','<<r.site<<",0,0,"<<r.balance<<','<<r.target<<",0,0,"
                    <<(r.transition==1?"window-open":"window-close")<<','<<r.window_since<<','
                    <<r.withdrawn_start<<','<<r.withdrawn_now<<','<<r.manager<<'\n';
                continue;
            }
            if(r.tick!=tick||r.actor<3||!r.site||r.site>=r.retired_since||r.retired_since>tick||
               (r.reentry?(r.role||r.balance||r.target||r.water||r.chance||r.independent||r.window_since||r.withdrawn_start||r.withdrawn_now||r.manager):
                   (r.retired_since!=tick||!career::work_time::tracked(r.role)||!r.target||
                    r.balance<r.target||r.balance>storage::capacity||!r.water||!r.chance||r.chance>=career::scale||r.window_since<r.site||r.window_since>r.tick||
                    r.tick-r.window_since<storage::goal::survey_interval||r.withdrawn_now<=r.withdrawn_start||
                    r.manager<3||r.manager==r.actor)))
                throw std::runtime_error("invalid career support receipt");
            out_<<r.tick<<','<<r.actor<<','<<r.site<<','<<r.retired_since<<','<<r.role<<','
                <<r.balance<<','<<r.target<<','<<r.water<<','<<r.chance<<','<<(r.reentry?"reentry":r.independent?"retired-independent":"retired")<<','<<r.window_since<<','
                <<r.withdrawn_start<<','<<r.withdrawn_now<<','<<r.manager<<'\n';
        }
        count_=0;
    }
    void flush(){if(count_||fault_)throw std::runtime_error("undrained support evidence");out_.flush();}
};
}
