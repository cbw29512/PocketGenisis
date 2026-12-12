#pragma once
#include "lab_evidence_file.hpp"
#include "../core/local_conflict_execution.hpp"
#include <algorithm>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>

namespace genesis::lab {
// Reservation is not durable publication. Drain only after a successful
// tick; the runner must publish with the matching checkpoint and manifest.
class ConflictEvidence {
    using Row=local_conflict::EncounterReceipt;
    static constexpr std::size_t capacity=descendant_capacity/2;
    std::unique_ptr<Row[]> pending_=std::make_unique<Row[]>(capacity);
    std::size_t size_{};
    std::uint64_t last_tick_{};
    EvidenceFile out_;
    template<class T,std::size_t N>
    void values(const std::array<T,N>& a){
        for(auto v:a)out_<<','<<unsigned(v);
    }
    static bool shape(const Row& r) noexcept {
        namespace c=local_conflict;
        const auto& p=r.pair;
        if(!c::valid(r.policy)||!r.tick||
           r.tick>(UINT64_MAX-c::tile_groups)/c::tile_groups||
           p.actor<3||p.other<3||p.actor==p.other||p.x>=width||p.y>=height||
           p.claimant_count<2||p.claimant_count>descendant_capacity||
           unsigned(p.resource)>1||
           r.event!=(c::event_namespace|(r.tick*c::tile_groups+2*(std::uint64_t(p.y)*width+p.x)+unsigned(p.resource)+1))||
           !personality_policy::valid(r.actor_traits)||!personality_policy::valid(r.other_traits)||
           r.actor_need<12||r.actor_need>100||r.other_need<12||r.other_need>100||
           !r.actor_health||r.actor_health>100||!r.before||r.before>100||
           r.after>r.before||r.damage!=r.before-r.after||
           r.actor.gate_roll>c::no_gate||r.actor.choice_roll>c::no_choice_roll||
           r.other_roll>c::no_choice_roll||r.escalation_roll>c::no_gate||r.damage_roll>c::no_gate||
           unsigned(r.actor.choice)>c::count||unsigned(r.other_choice)>c::count||
           unsigned(r.disposition)>unsigned(c::Disposition::fatal))return false;
        const bool hit=r.disposition==c::Disposition::injured||r.disposition==c::Disposition::fatal;
        if(hit!=bool(r.damage)||(!r.after)!=(r.disposition==c::Disposition::fatal))return false;
        if(hit&&(r.actor.choice!=c::confront||r.other_choice!=c::confront||
                 r.actor.gate_roll>=r.policy.decisions.winning_faces||
                 r.escalation_roll>=r.policy.escalation_faces||r.damage_roll>=c::faces))return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        const event_magnitude::Damage magnitude{r.severity_roll,r.detail_roll};
        if(!event_magnitude::valid(r.severity_roll,hit)||
           (hit?(!magnitude.valid()||magnitude.coordinate()!=r.damage_roll||
                  injury::severity_from_damage(r.damage_roll,r.damage)!=r.severity_roll):
                r.detail_roll||r.damage_roll!=c::no_gate))return false;
        const auto& peace=r.peace;
        if(peace.kind==c::Peace::none){
            if(peace.mover||peace.destination_plus_one)return false;
        }else{
            if(r.disposition!=c::Disposition::non_escalating||r.damage||
               (peace.mover!=p.actor&&peace.mover!=p.other)||
               !peace.destination_plus_one||peace.destination_plus_one>unsigned(width)*height)return false;
            const auto to=peace.destination_plus_one-1;
            if(std::abs(int(to%width)-int(p.x))+std::abs(int(to/width)-int(p.y))!=1)return false;
            if(peace.kind==c::Peace::retreat){
                if((peace.mover==p.actor?r.actor.choice:r.other_choice)!=c::retreat)return false;
            }else if(peace.kind==c::Peace::negotiated_yield){
                if(r.actor.choice!=c::negotiate||r.other_choice!=c::negotiate||
                   peace.mover!=(r.actor_need<=r.other_need?p.actor:p.other))return false;
            }else return false;
        }
        const bool meal=peace.kind==c::Peace::negotiated_yield&&p.resource==c::Resource::food;
        if(meal){
            const auto recipient=peace.mover==p.actor?p.other:p.actor;
            const auto hunger=recipient==p.actor?r.actor_need:r.other_need;
            if(peace.food_recipient!=recipient||peace.food_before!=1||peace.food_after||
               peace.hunger_before!=hunger||peace.hunger_after!=hunger-12)return false;
        }else if(peace.food_recipient||peace.food_before||peace.food_after||
                  peace.hunger_before||peace.hunger_after)return false;
        if(peace.water_recipient){
            if(peace.kind!=c::Peace::negotiated_yield||p.resource!=c::Resource::water||
               peace.water_recipient!=(peace.mover==p.actor?p.other:p.actor)||
               peace.water_before!=1||peace.water_after||peace.carried_before||
               peace.carried_after!=1)return false;
        }else if(peace.water_before||peace.water_after||peace.carried_before||peace.carried_after)return false;
#endif
        return true;
    }
public:
    explicit ConflictEvidence(const std::string& prefix):out_(prefix+".conflicts.csv"){
        out_.exceptions(std::ios::badbit|std::ios::failbit);
        out_<<"tick,event_id,actor_id,other_id,x,y,resource,claimants,stock,actor_need,other_need,actor_health,health_before,health_after,damage,gate_faces,escalation_faces,max_damage";
        for(const char* prefix_name:{"base","actor_available","other_available","actor_faces","other_faces"})
            for(unsigned i=0;i<local_conflict::count;++i)out_<<','<<prefix_name<<'_'<<i;
        for(const char* prefix_name:{"actor_trait","other_trait"})
            for(unsigned i=0;i<personality_policy::trait_count;++i)out_<<','<<prefix_name<<'_'<<i;
        out_<<",actor_admitted,other_admitted,gate_roll,actor_roll,actor_choice,other_roll,other_choice,escalation_roll,damage_roll";
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        out_<<",peace_kind,peace_mover,peace_destination_plus_one,peace_food_recipient,peace_food_before,peace_food_after,peace_hunger_before,peace_hunger_after,severity_roll,detail_roll,peace_water_recipient,peace_water_before,peace_water_after,peace_carried_before,peace_carried_after";
#endif
        out_<<",disposition\n";
    }
    ConflictEvidence(const ConflictEvidence&)=delete;
    ConflictEvidence& operator=(const ConflictEvidence&)=delete;
    bool reserve(const Row* rows,std::size_t n) noexcept {
        if(size_||!rows||!n||n>capacity||rows[0].tick<=last_tick_)return false;
        for(std::size_t i=0;i<n;++i){
            if(!shape(rows[i])||rows[i].tick!=rows[0].tick||
               (i&&rows[i].event<=rows[i-1].event))return false;
        }
        std::copy_n(rows,n,pending_.get());size_=n;return true;
    }
    void drain(){
        for(std::size_t i=0;i<size_;++i){
            const auto& r=pending_[i];const auto& p=r.pair;
            out_<<r.tick<<','<<r.event<<','<<p.actor<<','<<p.other<<','<<p.x<<','<<p.y
                <<','<<unsigned(p.resource)<<','<<p.claimant_count<<",1,"<<r.actor_need<<','<<r.other_need
                <<','<<r.actor_health<<','<<r.before<<','<<r.after<<','<<r.damage
                <<','<<r.policy.decisions.winning_faces<<','<<r.policy.escalation_faces
                <<','<<r.policy.maximum_damage;
            values(r.policy.decisions.baseline);values(r.actor_available);values(r.other_available);
            values(r.actor.exposure.distribution.count);values(r.other.distribution.count);
            values(r.actor_traits);values(r.other_traits);
            out_<<','<<r.actor.exposure.admitted<<','<<r.other.admitted<<','<<r.actor.gate_roll
                <<','<<r.actor.choice_roll<<','<<unsigned(r.actor.choice)<<','<<r.other_roll
                <<','<<unsigned(r.other_choice)<<','<<r.escalation_roll<<','<<r.damage_roll;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            out_<<','<<unsigned(r.peace.kind)<<','<<r.peace.mover<<','<<r.peace.destination_plus_one
                <<','<<r.peace.food_recipient<<','<<r.peace.food_before<<','<<r.peace.food_after
                <<','<<r.peace.hunger_before<<','<<r.peace.hunger_after
                <<','<<r.severity_roll<<','<<r.detail_roll
                <<','<<r.peace.water_recipient<<','<<r.peace.water_before<<','<<r.peace.water_after
                <<','<<r.peace.carried_before<<','<<r.peace.carried_after;
#endif
            out_<<','<<unsigned(r.disposition)<<'\n';
        }
        if(size_)last_tick_=pending_[0].tick;
        size_=0;
    }
    void flush(){drain();out_.flush();}
};
}
