#pragma once
#include "multi_field.hpp"
#include "career_review_transaction.hpp"

namespace genesis::workplace_review {
using namespace career;
using workplace_responsibility::Role;
using workplace_responsibility::Position;
inline constexpr unsigned version=1;
struct Place {Position* position;unsigned slot;Role role;};
inline bool finish(const World& w,const discovery::State& knowledge,
                   const construction::State& sites,multi_field::State& farms) noexcept {
    if(!multi_field::unique_primary(farms))return false;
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
        const auto* c=live_citizen(w,p.manager);
        if(!c||!c->health||w.tick<c->birth_tick)return false;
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
        unsigned initial_age=0;
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
        initial_age=c->initial_age_years;
#endif
        const auto result=employment::review_employed(staffing,state,w.seed,c->id,w.tick,
            c->birth_tick,initial_age,ticks_per_year,true,discovery::available(*c),options,
            c->personality,ctx,[&](const employment::ReviewReceipt& receipt) noexcept {
                if(!position::sink||receipt.entry.after.role_id!=state.role_id||
                   receipt.entry.after.status!=employment::Status::employed)return false;
                position::record({w.tick,c->id,sites.sites[place.slot].started,p.since,
                    p.assignments,p.vacancies,place.slot,unsigned(place.role),position::Event::reviewed,
                    receipt.entry.after.review.last_age,unsigned(receipt.decision),
                    unsigned(ctx.current_rank),receipt.reconsider_factor,receipt.reconsider_bps,
                    slots[index].demand.required,slots[index].demand.staffed});
                return true;
            });
        if(result!=employment::ReviewResult::committed)return false;
        p.review=state.review;
    }
    return true;
}
}
