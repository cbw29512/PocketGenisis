#pragma once
// One previously manufactured basic item crosses actual walkable land by
// one paid worker and is admitted only on a subsequent qualified tick.
#include "../core/integrated_world.hpp"
#include "../core/military_equipment_delivery_schedule.hpp"
#include <memory>
#include <stdexcept>

namespace genesis::lab::military_delivery_cases {
inline void verify(const integrated::State& original,std::uint64_t maker,
        std::uint64_t volunteer,std::uint64_t governor,std::uint64_t organization,
        military::recruitment::Policy policy) {
    const auto check=[](bool ok,const char* why) {
        if(!ok)throw std::runtime_error(why);
    };
    auto s=std::make_unique<integrated::State>(original);
    auto& w=s->world;
    // Read-only identity lookup cannot mutate live residents. Resolve
    // each actual current slot before staging controlled placement/work.
    const auto carrier_slot=live_slot(w,maker),target_slot=live_slot(w,volunteer);
    auto* carrier=carrier_slot>=2&&carrier_slot<live_capacity?
        &w.descendants[carrier_slot-2]:nullptr;
    auto* target=target_slot>=2&&target_slot<live_capacity?
        &w.descendants[target_slot-2]:nullptr;
    const auto* chair=live_citizen(w,governor);
    check(carrier&&target&&chair&&policy.configured&&policy.acceptance_faces<100,
          "valid producer, adult volunteer and chair needed for delivery");
    const auto source=unsigned(carrier->y)*width+carrier->x;
    auto& stock=s->military_equipment;
    auto& supplies=s->wild.raw_hides;
    const auto* basic=military::equipment::find(stock,2);
    check(basic&&basic->kind==military::equipment::Kind::basic&&
          basic->tile==source&&!basic->holder&&
          stock.manufactured==supplies.equipment_made,
          "a real, unissued source-backed basic service item is required");
    // Controlled world placement creates an adjacent civilian candidate,
    // not a free move credited to the simulation or an item teleported.
    constexpr int dx[]={1,-1,0,0},dy[]={0,0,1,-1};
    bool placed=false;
    for(unsigned side=0;side<4;++side){
        const int x=int(carrier->x)+dx[side],y=int(carrier->y)+dy[side];
        if(!land_walkable(w,x,y)||
           !sanctuary_step_allowed(w,carrier->x,carrier->y,x,y))continue;
        const auto before=*target;
        target->x=static_cast<std::uint16_t>(x);
        target->y=static_cast<std::uint16_t>(y);
        if(polity::membership(w,s->sites,s->farms,s->residences,*target).polity==
           organization){placed=true;break;}
        *target=before;
    }
    check(placed,"no legal adjacent member tile for real equipment delivery");
    const auto goal=unsigned(target->y)*width+target->x;
    carrier->action=Action::idle;
    target->action=Action::idle;
    const auto paid_before=carrier->career_time.ticks[
        career::work_time::index(unsigned(career::registry::Role::material_processor))];
    const auto original_rations=target->carried;
    military::delivery_schedule::Receipt moved{};
    {
        project_labor::Scope budget;
        work_accident::Capture hazards;
        const auto advance=[&](military::recruitment::Policy p) noexcept {
            return military::delivery_schedule::advance(w,s->knowledge,s->sites,
                s->farms,s->residences,s->upkeep.roles,stock,supplies,nullptr,p,moved);
        };
        check(!advance({})&&!moved.asset&&!stock.transported,
              "unconfigured delivery fabricated a transport event");
        check(advance(policy)&&moved.asset==2&&moved.carrier==maker&&
              moved.volunteer==volunteer&&moved.chair==governor&&
              moved.source==source&&moved.destination==goal&&
              moved.consent.accepted&&moved.tick==w.tick&&
              stock.transported==1&&stock.assets[1].tile==goal&&
              stock.assets[1].carrier==maker&&stock.assets[1].transport_tick==w.tick&&
              carrier->action==Action::process_material&&
              unsigned(carrier->y)*width+carrier->x==goal&&
              carrier->career_time.ticks[
                career::work_time::index(unsigned(career::registry::Role::material_processor))]==
                paid_before+1&&military::equipment::valid(w,stock)&&
              hides::valid(supplies,w.tick)&&
              stock.manufactured==supplies.equipment_made,
              "actual cardinal paid equipment delivery or stock provenance invalid");
        check(!advance(policy)&&!moved.asset&&stock.transported==1,
              "same-tick delivery repeated paid work or moved the same item twice");
    }
    ++w.tick;target->action=Action::idle;
    {
        project_labor::Scope enrolment;
        military::recruitment::Consent consent{};
        check(military::admission::enlist(w,s->knowledge,s->sites,s->farms,
                  s->residences,s->upkeep.roles,stock,supplies,*chair,*target,
                  organization,2,nullptr,policy,consent)&&consent.accepted&&
              target->military_service.status==military::service::Status::active&&
              stock.assets[1].holder==volunteer&&
              target->carried.food==original_rations.food&&
              target->carried.water==original_rations.water&&
              stock.manufactured==supplies.equipment_made&&
              military::admission::valid_custody(w,stock)&&hides::valid(supplies,w.tick),
              "real paid delivery did not lead to conserved later voluntary service");
    }
}
} // namespace genesis::lab::military_delivery_cases
