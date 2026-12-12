#pragma once
#include "lab_evidence_file.hpp"
#include "lab_personality_parenthood_audit.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "../core/spectrum_disaster.hpp"
#endif
#include <fstream>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>

namespace genesis::lab {
// Existing segmented runner owns durable commit; this buffer owns no RNG.
// At most two receipts for each due pregnancy in one authoritative tick.
class ParenthoodPersonalityEvidence {
    using Receipt=personality_development::Receipt;
    using Batch=personality_development::parenthood::Batch;
    static constexpr std::size_t capacity=2*pregnancy_capacity;
    std::unique_ptr<Receipt[]> pending_{new Receipt[capacity]};
    std::size_t count_{};
    EvidenceFile out_;
    static std::string new_path(const std::string& prefix){
        namespace p=personality_development::parenthood;
        if(p::sink||p::failed)throw std::runtime_error("personality evidence unavailable or failed");
        const auto path=prefix+".personality-events.csv";
        // A segment writer owns a fresh file. Reject before opening so a
        // duplicate instance cannot truncate existing history.
        if(std::filesystem::exists(std::filesystem::symlink_status(path)))
            throw std::runtime_error("personality evidence file already exists");
        return path;
    }
    static bool collect(void* context,const Batch& batch,unsigned n) noexcept {
        auto& self=*static_cast<ParenthoodPersonalityEvidence*>(context);
        if(n>batch.size()||n>capacity-self.count_)return false;
        for(unsigned i=0;i<n;++i)self.pending_[self.count_++]=batch[i];
        return true;
    }
    void write(const Receipt& r){
        namespace p=personality_development::parenthood;
        const auto& e=r.source;
        const auto child=e.experience==personality_development::Experience::parenthood?
            (e.event_id&~p::source_tag):0;
        out_<<e.tick<<','<<e.pixel_id<<','<<e.event_id<<','<<child
            <<','<<e.sequence<<','<<personality_development::version<<','<<unsigned(e.experience)
            <<','<<unsigned(e.impact)<<','<<e.significance<<','<<r.roll<<','<<unsigned(r.trait)
            <<','<<r.requested_delta<<','<<r.applied_delta;
        for(auto t:r.before)out_<<','<<unsigned(t);
        for(auto t:r.after)out_<<','<<unsigned(t);
        out_<<'\n';
    }
public:
    explicit ParenthoodPersonalityEvidence(const std::string& prefix):
        out_(new_path(prefix)){
        namespace p=personality_development::parenthood;
        out_.exceptions(std::ios::badbit|std::ios::failbit);
        out_<<"tick,pixel_id,event_id,child_id,sequence,law_version,experience,impact,significance,roll_zero_based,trait,requested_delta,applied_delta";
        constexpr const char* names[]={"curiosity","diligence","compassion","creativity","sociability","risk_tolerance"};
        for(const auto* name:names)out_<<",before_"<<name;
        for(const auto* name:names)out_<<",after_"<<name;
        out_<<'\n';out_.flush();
        p::context=this;p::sink=collect;
    }
    ParenthoodPersonalityEvidence(const ParenthoodPersonalityEvidence&)=delete;
    ParenthoodPersonalityEvidence& operator=(const ParenthoodPersonalityEvidence&)=delete;
    ~ParenthoodPersonalityEvidence(){
        namespace p=personality_development::parenthood;
        p::sink=nullptr;p::context=nullptr;
    }
    void reconcile(const World& world,std::uint64_t first_birth
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                   ,const spectrum_disaster::Batch* disaster=nullptr
                   ,const military::war::Batch* war=nullptr
#endif
                   ){
        namespace p=personality_development::parenthood;
        if(p::failed||!parenthood_audit::complete(world,first_birth,pending_.get(),count_
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                ,war
#endif
                )){
            p::failed=true;
            throw std::runtime_error("incomplete or inconsistent parenthood tick evidence");
        }
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(disaster&&disaster->tick){
            try{
                if(disaster->tick!=world.tick||disaster->size>disaster->rows.size())
                    throw std::runtime_error("invalid disaster personality batch boundary");
                const auto event=spectrum_disaster::personality_tag|annual_world::year_at(world.tick);
                for(std::size_t i=0;i<disaster->size;++i){
                    const auto& row=disaster->rows[i];const auto& r=row.experience;
                    const bool expected=!row.protected_target&&row.after;
                    if(r.valid!=expected)throw std::runtime_error("missing or foreign disaster experience");
                    if(!expected)continue;
                    const auto& e=r.source;
                    if(e.pixel_id!=row.id||e.event_id!=event||e.tick!=world.tick||
                       e.experience!=personality_development::Experience::disaster_survival||
                       e.impact!=personality_development::Impact::civilization_shattering||
                       e.significance!=spectrum_disaster::survivor_significance||
                       !storage::personality_evidence::valid(r,world.seed))
                        throw std::runtime_error("invalid disaster experience receipt");
                    write(r);
                }
            }catch(...){p::failed=true;throw;}
        }
#endif
        drain();
    }
    void drain(){
        namespace p=personality_development::parenthood;
        if(p::failed)throw std::runtime_error("personality delivery evidence admission failed");
        try{
        for(std::size_t i=0;i<count_;++i)write(pending_[i]);
        count_=0;
        }catch(...){p::failed=true;throw;}
    }
    void flush(){
        drain();
        try{out_.flush();}catch(...){personality_development::parenthood::failed=true;throw;}
    }
};
}
