#pragma once
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
#error "Military economy belongs to the unified laboratory profile"
#endif
#include "military_consequences.hpp"

namespace genesis::military::economy {
// A derived receipt, not another inventory or a forecast of lost output.
// Each actual duty tick is one exclusive opportunity. Carried supplies
// are custody, not consumption; death makes them inaccessible.
struct Costs {
    std::uint64_t polity{},duty{},condition{},retired{},food_held{},water_held{};
    std::uint64_t deaths{},departures{},wounded{},impaired{},fit{};
    std::uint64_t inaccessible_food{},inaccessible_water{},burdened_water_held{};
    std::uint64_t protective_condition{},protective_retired{};
};
struct Report {bool accepted{};Costs a{},b{};};
inline Report summarize(const strategic::Book& proposals,const deployment::Book& paid,
        const consequences::Book& effects,std::uint64_t seed,std::uint64_t tick,
        std::uint64_t next_id,std::size_t index) noexcept {
    if(!strategic::valid(proposals,seed,tick,next_id)||
       !deployment::valid(paid,proposals,seed,tick,next_id)||
       !consequences::valid(effects,paid,seed)||index>=effects.records.size())return {};
    const auto& d=paid.records[index];
    const auto* source=strategic::entry(proposals,d.decision);
    if(!source)return {};
    const auto& proposal=source->decision;
    Report report{};report.a.polity=proposal.initiator;report.b.polity=proposal.defender;
    const auto offset=d.offset-paid.retired_members.count;
    for(unsigned i=0;i<d.count;++i){
        const auto& m=paid.members[offset+i];const auto& row=effects.rows[offset+i];
        auto& cost=m.organization==proposal.initiator?report.a:report.b;
        cost.duty+=m.duty_after-m.duty_before;
        cost.condition+=m.before-m.after;cost.retired+=!m.after;
        cost.protective_condition+=m.protection_before-m.protection_after;
        cost.protective_retired+=m.protection_asset&&!m.protection_after;
        cost.food_held+=m.food;cost.water_held+=m.water;
        if(m.water_burden)cost.burdened_water_held+=m.water;
        switch(row.effect){
        case consequences::Effect::fit:++cost.fit;break;
        case consequences::Effect::wounded:++cost.wounded;break;
        case consequences::Effect::impaired:++cost.impaired;break;
        case consequences::Effect::departed:++cost.departures;break;
        case consequences::Effect::deceased:
            ++cost.deaths;cost.inaccessible_food+=m.food;cost.inaccessible_water+=m.water;break;
        default:return {};
        }
    }
    report.accepted=true;return report;
}
// Cross-owner validation for the current event. Older exported archive
// segments need the shared historical lookup, not a fictitious living actor.
inline bool reconciles_current(const World& w,const deployment::Book& paid,
        const consequences::Book& effects) noexcept {
    if(paid.records.empty())return effects.records.empty();
    if(w.descendant_count>descendant_capacity||w.archive_count>history_capacity||
       effects.records.size()>paid.records.size())return false;
    for(std::size_t i=paid.records.size();i>0;--i){
        const auto& d=paid.records[i-1];
        if(d.tick!=w.tick)break;
        if(d.offset<paid.retired_members.count)return false;
        const auto offset=d.offset-paid.retired_members.count;
        if(offset>paid.members.size()||d.count>paid.members.size()-offset)return false;
        const bool applied=i<=effects.records.size();
        if(applied&&(offset>effects.rows.size()||d.count>effects.rows.size()-offset))return false;
        for(unsigned j=0;j<d.count;++j){
            const auto& m=paid.members[offset+j];
            const auto* person=live_citizen(w,m.actor);
            const DeathRecord* death=nullptr;
            if(!person){
                for(std::size_t k=w.archive_count;k>0;--k){
                    const auto& record=w.archive[k-1];
                    if(record.death_tick!=w.tick)break;
                    if(record.citizen.id==m.actor){death=&record;person=&record.citizen;break;}
                }
            }
            if(!person||!valid_military_service(*person,w.tick)||
               person->military_service.duty!=m.duty_after||
               person->military_service.training!=m.training||
               person->military_service.last_action!=w.tick||
               person->military_service.organization!=m.organization||
               person->carried.food!=m.food||person->carried.water!=m.water||
               person->carried.food_until!=m.food_until||
               person->carried.water_source_plus_one!=m.water_source_plus_one||
               person->carried.water_source_burden!=m.water_burden||
               unsigned(person->y)*width+person->x!=m.tile||!valid_diseases(*person)||is_ill(*person))return false;
            for(unsigned k=0;k<disease_count;++k)
                if(person->diseases[k].immunity!=m.immunity[k]||
                   person->diseases[k].resistance!=m.resistance[k])return false;
            if(applied){
                const auto& row=effects.rows[offset+j];
                if(row.actor!=m.actor)return false;
                if(row.effect==consequences::Effect::deceased){
                    if(!death||death->cause!=DeathCause::warfare||
                       person->military_service.status!=service::Status::deceased)return false;
                }else if(death)return false;
                if(row.effect==consequences::Effect::departed&&
                   person->military_service.status!=service::Status::deserted)return false;
                if(person->impairment.percent!=row.impairment_after)return false;
            }else if(death)return false;
        }
    }
    return portable::valid_ledger(w);
}
}
