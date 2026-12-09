#pragma once
#include "multi_field.hpp"
#include "career_review_transaction.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "career_support.hpp"
#endif

namespace genesis::workplace_review {
using namespace career;
using workplace_responsibility::Role;
using workplace_responsibility::Position;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline constexpr unsigned version=7;
using Place=workplace_transfer::Place;
#else
inline constexpr unsigned version=1;
struct Place {Position* position;unsigned slot;Role role;};
#endif
inline bool finish(World& w,const discovery::State& knowledge,
                   const construction::State& sites,multi_field::State& farms
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                   ,const storage::State* reserve=nullptr
#endif
                   ) noexcept {
    if(!multi_field::unique_primary(farms))return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(reserve&&!career_support::observe(w,knowledge,sites,farms,*reserve))return false;
#endif
    std::array<Place,construction::field_count+construction::enclosure_count+construction::store_count> all{};
    for(unsigned i=0;i<construction::field_count;++i)
        all[i]={&farms.roles[i],construction::field_slot(i),Role::farmer};
    for(unsigned i=0;i<construction::enclosure_count;++i)
        all[construction::field_count+i]={&multi_field::herder_position(farms,i),
                                          construction::enclosure_slot(i),Role::livestock_handler};
    for(unsigned i=0;i<construction::store_count;++i)
        all[construction::field_count+construction::enclosure_count+i]={&multi_field::store_position(farms,i),
                                          construction::store_slot(i),Role::storekeeper};
    constexpr std::array<Role,3> roles{Role::farmer,Role::livestock_handler,Role::storekeeper};
    std::array<employment::Slot,3> slots{};
    for(unsigned i=0;i<roles.size();++i){
        auto& s=slots[i];s.role_id=unsigned(roles[i]);
        for(const auto& place:all){
            if(place.role!=roles[i])continue;
            if(sites.sites[place.slot].stage==construction::Stage::complete)++s.demand.required;
            if(place.position->manager)++s.demand.staffed;
        }
        s.available=s.demand.required!=0;
        s.technology=s.available?Opportunity::operational:Opportunity::not_established;
        // A single required position is not surplus. No invented jobs or
        // retirement support can release an incumbent.
        if(s.demand.staffed>s.demand.required)return false;
    }
    for(const auto& place:all){
        auto& p=*place.position;
        if(!p.manager)continue;
        const auto slot=live_slot(w,p.manager);
        if(slot<2||slot>=live_capacity)return false;
        auto* c=&w.descendants[slot-2];
        if(!c->health||w.tick<c->birth_tick)return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(p.since==w.tick)continue;
#endif
        if((w.tick-c->birth_tick)%ticks_per_year)continue;
        const auto age=biological_age_years(*c,w.tick);
        if(age<18||p.review.last_age>=age)continue;
        std::array<selection::Option,3> options{};
        for(unsigned i=0;i<roles.size();++i){
            const auto role=roles[i];bool accessible=false;
            for(const auto& target:all){
                if(target.role!=role||target.position->manager)continue;
                const auto& site=sites.sites[target.slot];
                if(site.stage==construction::Stage::complete&&
                   workplace_responsibility::distance(*c,site)<=workplace_responsibility::local_radius)
                    accessible=true;
            }
            options[i]={static_cast<std::uint16_t>(role),registry::intent(role),{},50,
                accessible,workplace_responsibility::qualified(w,knowledge,*c,role),false};
        }
        employment::State state{static_cast<std::uint16_t>(place.role),employment::Status::employed,p.since,p.review};
        Context ctx{};ctx.current_rank=workplace_responsibility::experience_rank(*c,place.role);
        auto staffing=slots;
        const auto index=employment::index(slots,state.role_id);
        if(index==slots.size())return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        const Place* destination=nullptr;Citizen* helper=nullptr;
        for(const auto& target:all){
            if(target.role==place.role||target.position->manager||
               target.position->assignments==UINT64_MAX||
               !workplace_transfer::paid_here(w,knowledge,sites.sites[target.slot],*c,target.role))continue;
            destination=&target;break;
        }
        const auto support=reserve?career_support::offer(w,knowledge,sites,farms,*reserve,*c,true):career_support::Offer{};
        const auto retirement_chance=support.site?career_support::chance(*c,w.tick):0;
        if((destination||retirement_chance)&&p.assignments!=UINT64_MAX&&
           slots[index].demand.staffed==slots[index].demand.required)
            helper=workplace_transfer::replacement(w,knowledge,sites.sites[place.slot],farms,*c,place.role);
        if(helper){
            // Count only the actual replacement; no invented surplus.
            ++staffing[index].demand.staffed;
            for(auto& option:options)option.available=destination&&option.role_id==unsigned(destination->role);
            ctx.support_available=retirement_chance!=0;
            ctx.retirement_chance_bps=retirement_chance;
            ctx.early_withdrawal_eligible=c->health<50;
        }
        const auto review_demand=staffing[index].demand;
        bool transferred=false,retired=false;
#endif
        unsigned initial_age=0;
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
        initial_age=c->initial_age_years;
#endif
        const auto result=employment::review_employed(staffing,state,w.seed,c->id,w.tick,
            c->birth_tick,initial_age,ticks_per_year,true,
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            workplace_transfer::fit_after_work(*c),
#else
            discovery::available(*c),
#endif
            options,
            c->personality,ctx,[&](const employment::ReviewReceipt& receipt) noexcept {
                if(!position::sink)return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                const bool retiring=receipt.entry.after.status==employment::Status::retired;
                if(retiring&&(!helper||!support.site||!retirement_chance))return false;
                if(!retiring&&receipt.entry.after.status!=employment::Status::employed)return false;
                const bool changing=!retiring&&receipt.entry.after.role_id!=state.role_id;
                if(changing&&(!helper||!destination||receipt.entry.after.role_id!=unsigned(destination->role)))return false;
#else
                if(receipt.entry.after.status!=employment::Status::employed||receipt.entry.after.role_id!=state.role_id)return false;
#endif
                position::record({w.tick,c->id,sites.sites[place.slot].started,p.since,
                    p.assignments,p.vacancies,place.slot,unsigned(place.role),position::Event::reviewed,
                    receipt.entry.after.review.last_age,unsigned(receipt.decision),
                    unsigned(ctx.current_rank),receipt.reconsider_factor,receipt.reconsider_bps,
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                    review_demand.required,review_demand.staffed});
                if(retiring){
                    if(!career_support::retire(w,knowledge,sites,farms,place,*c,*helper,support,retirement_chance))return false;
                    retired=true;
                }else if(changing){
                    if(!workplace_transfer::commit(w,knowledge,sites,farms,place,*destination,*c,*helper))return false;
                    transferred=true;
                }
#else
                    slots[index].demand.required,slots[index].demand.staffed});
#endif
                return true;
            });
        if(result!=employment::ReviewResult::committed)return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(retired)continue;
        if(transferred){
            const auto dest_index=employment::index(slots,state.role_id);
            if(dest_index==slots.size())return false;
            ++slots[dest_index].demand.staffed;
            continue;
        }
#endif
        p.review=state.review;
    }
    return true;
}
}
