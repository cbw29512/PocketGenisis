#pragma once
#include "lab_evidence_file.hpp"
#include "../core/military_war_runtime.hpp"
#include "../storage/personality_evidence.hpp"
#include <fstream>
#include <memory>
#include <stdexcept>

namespace genesis::lab {
// A single reserved batch per annual review. File writes occur only
// after a successful enclosing tick; the existing segment/checkpoint
// protocol owns durable publication. No additional random draws.
class WarEvidence {
    using Batch=military::war::Batch;
    std::unique_ptr<Batch> pending_;
    EvidenceFile wars_,people_;
    std::uint64_t last_tick_{};
    military::war::runtime::Binding binding_;
public:
    explicit WarEvidence(const std::string& prefix):
        pending_(std::make_unique<Batch>()),wars_(prefix+".wars.csv"),
        people_(prefix+".war-participants.csv"),
        binding_(this,[](void* ctx,const Batch& b) noexcept {
            return static_cast<WarEvidence*>(ctx)->reserve(b);
        }){
        wars_.exceptions(std::ios::badbit|std::ios::failbit);
        people_.exceptions(std::ios::badbit|std::ios::failbit);
        wars_<<"tick,event_id,incident_id,aggressor,defender,chair_id,compact,willingness_faces,willingness_roll,gate_faces,gate_roll,side_a,strength_a,side_b,strength_b,roll_a,roll_b,tie_roll,winner,severity,participants,wounded,dead,survived,deserted\n";
        people_<<"tick,event_id,pixel_id,organization,term,asset_id,grade,strength,condition,condition_after,duty_before,duty_after,ration_food,ration_water,ration_food_until,ration_water_source_plus_one,ration_water_burden,desertion_faces,desertion_roll,deserted,winning_faces,roll,severity,health_before,health_after,damage,outcome,personality_sequence,personality_tick,personality_impact,personality_significance,personality_roll,personality_trait,requested_delta,applied_delta";
        constexpr const char* names[]={"curiosity","diligence","compassion","creativity","sociability","risk_tolerance"};
        for(const auto* n:names)people_<<",before_"<<n;
        for(const auto* n:names)people_<<",after_"<<n;
        people_<<'\n';
    }
    const Batch* pending() const noexcept{return pending_->size?pending_.get():nullptr;}
    bool reserve(const Batch& b) noexcept {
        if(pending_->size||!b.assessment.accepted||!b.event||!b.size||
           b.size>b.rows.size()||b.assessment.tick<=last_tick_)return false;
        *pending_=b;return true;
    }
    void drain(std::uint64_t seed,std::uint64_t tick){
        const auto& b=*pending_;if(!b.size)return;
        const auto& a=b.assessment;const auto& c=a.proposed;
        if(a.tick!=tick||b.event!=military::war::event_id(a.incident))
            throw std::runtime_error("uncommitted war evidence");
        std::uint64_t sa=0,sb=0;
        unsigned wounded=0,dead=0,deserted=0;
        for(std::size_t i=0;i<b.size;++i){
            const auto& r=b.rows[i];const auto& m=r.member;
            if(!m.pixel||!m.strength||m.health!=r.hit.health_before||
               !m.food||m.food>3||m.water!=1||m.food_until<=tick||
               !m.water_source||m.water_source>width*height||
               m.condition<=1||r.condition_after!=m.condition-1||
               r.duty_before==UINT64_MAX||r.duty_after!=r.duty_before+1||
               r.desertion_faces>99||r.desertion_roll>100||
               bool(r.desertion_faces)!=bool(r.desertion_roll)||
               r.deserted!=(r.desertion_roll&&r.desertion_roll<=r.desertion_faces)||
               (r.hit.damage&&r.desertion_roll)||
               r.hit.health_after>r.hit.health_before||
               r.hit.damage!=r.hit.health_before-r.hit.health_after||
               r.hit.source!=injury::Source::warfare||
               (m.organization!=c.a.polity&&m.organization!=c.b.polity)||
               !event_magnitude::valid(r.severity,r.hit.damage!=0)||
               r.experience.valid!=bool(r.hit.health_after))
                throw std::runtime_error("invalid war participant evidence");
            if(r.experience.valid&&(!storage::personality_evidence::valid(r.experience,seed)||
                r.experience.source.pixel_id!=m.pixel||r.experience.source.event_id!=b.event||
                r.experience.source.tick!=tick))
                throw std::runtime_error("invalid war personality evidence");
            (m.organization==c.a.polity?sa:sb)+=m.strength;
            wounded+=r.hit.outcome==injury::Outcome::injured;
            dead+=r.hit.outcome==injury::Outcome::fatal;deserted+=r.deserted;
        }
        if(sa!=c.a.strength||sb!=c.b.strength)throw std::runtime_error("war strength mismatch");
        wars_<<tick<<','<<b.event<<','<<a.incident<<','<<a.aggressor<<','<<a.defender
             <<','<<a.chair<<','<<a.compact<<','<<a.willingness_faces<<','<<a.willingness_roll
             <<','<<a.gate_faces<<','<<a.gate_roll<<','<<c.a.polity<<','<<c.a.strength
             <<','<<c.b.polity<<','<<c.b.strength<<','<<c.roll_a<<','<<c.roll_b
             <<','<<c.tie_roll<<','<<c.winner<<','<<a.severity<<','<<b.size<<','<<wounded
             <<','<<dead<<','<<b.size-dead<<','<<deserted<<'\n';
        for(std::size_t i=0;i<b.size;++i){
            const auto& r=b.rows[i];const auto& m=r.member;const auto& e=r.experience;
            people_<<tick<<','<<b.event<<','<<m.pixel<<','<<m.organization<<','<<m.term
                <<','<<m.asset<<','<<unsigned(r.grade)<<','<<m.strength<<','<<m.condition
                <<','<<r.condition_after<<','<<r.duty_before<<','<<r.duty_after
                <<','<<m.food<<','<<m.water<<','<<m.food_until<<','<<m.water_source<<','<<m.water_burden
                <<','<<r.desertion_faces<<','<<r.desertion_roll<<','<<r.deserted
                <<','<<r.winning_faces<<','<<r.roll<<','<<r.severity<<','<<r.hit.health_before
                <<','<<r.hit.health_after<<','<<r.hit.damage<<','<<unsigned(r.hit.outcome);
            if(e.valid){
                people_<<','<<e.source.sequence<<','<<e.source.tick<<','<<unsigned(e.source.impact)
                    <<','<<e.source.significance<<','<<e.roll<<','<<unsigned(e.trait)
                    <<','<<e.requested_delta<<','<<e.applied_delta;
                for(auto x:e.before)people_<<','<<unsigned(x);
                for(auto x:e.after)people_<<','<<unsigned(x);
            }else for(unsigned j=0;j<20;++j)people_<<',';
            people_<<'\n';
        }
        last_tick_=tick;pending_->size=0;
    }
    void flush(){if(pending_->size)throw std::runtime_error("undrained war evidence");wars_.flush();people_.flush();}
};
}
