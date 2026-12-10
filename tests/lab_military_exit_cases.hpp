#pragma once
// The canonical service-admission gate remains closed. These controlled
// books exercise the real conserved materials and existing service owner.
#include "../core/military_training_equipment.hpp"
#include <memory>
#include <stdexcept>

namespace genesis::lab::military_exit_cases {
inline void verify(){
    const auto check=[](bool ok,const char* why){
        if(!ok)throw std::runtime_error(why);
    };
    auto w=std::make_unique<World>();
    w->tick=20*ticks_per_year;
    w->descendant_count=1;
    w->next_citizen_id=4;
    auto& c=w->descendants[0];
    c.id=3;c.health=100;c.x=1;c.y=1;
    const auto tile=unsigned(c.y)*width+c.x;
    auto materials=std::make_unique<hides::Store>();
    auto& stone=w->tiles[tile].stone;
    stone=1;
    check(military::service::enlist(c.military_service,c.id,c.birth_tick,w->tick,1,0,
                          []() noexcept{return true;})&&
          !military::service::runtime_admitted(c.military_service)&&
          material_tools::craft(materials->tools,tile,stone)&&!stone&&
          material_tools::assign(materials->tools,tile,c.id)&&
          hides::valid(*materials,w->tick)&&
          material_tools::custodians_match_world(materials->tools,*w),
          "actual source-backed staged military exit fixture");
    const auto original=c.military_service;
    const auto remaining=materials->tools.remaining[tile];
    check(!military::training_equipment::desert(*w,c,*materials,
              []() noexcept{return false;})&&
          c.military_service.status==original.status&&
          !c.military_service.ended&&materials->tools.custodian[tile]==c.id&&
          materials->tools.active_custodies==1,
          "unverified desertion changed persistent service or workshop custody");
    auto invalid=std::make_unique<hides::Store>(*materials);
    invalid->tools.crafted=0;
    check(!hides::valid(*invalid,w->tick)&&
          !military::training_equipment::desert(*w,c,*invalid,
              []() noexcept{return true;})&&
          c.military_service.status==military::service::Status::active&&
          invalid->tools.custodian[tile]==c.id,
          "invalid manufactured stock allowed desertion with lost custody");
    invalid->tools.crafted=1;
    invalid->tools.custodian[tile]=4;
    check(hides::valid(*invalid,w->tick)&&
          !material_tools::custodians_match_world(invalid->tools,*w)&&
          !military::training_equipment::desert(*w,c,*invalid,
              []() noexcept{return true;})&&
          invalid->tools.custodian[tile]==4&&
          c.military_service.status==military::service::Status::active,
          "unowned equipment passed the world custody validation");
    invalid.reset();
    check(!military::training_equipment::end_service(
              *w,c,*materials,military::service::Status::deceased,
              []() noexcept{return true;})&&
          !military::training_equipment::end_service(
              *w,c,*materials,military::service::Status::active,
              []() noexcept{return true;})&&
          c.military_service.status==military::service::Status::active&&
          materials->tools.custodian[tile]==c.id,
          "generic exit bypassed the death archive or active service gate");
    check(military::training_equipment::desert(*w,c,*materials,
              []() noexcept{return true;})&&
          c.military_service.status==military::service::Status::deserted&&
          c.military_service.ended==w->tick&&c.military_service.terms==1&&
          !materials->tools.active_custodies&&!materials->tools.custodian[tile]&&
          materials->tools.remaining[tile]==remaining&&
          !materials->tools.used&&hides::valid(*materials,w->tick)&&
          material_tools::custodians_match_world(materials->tools,*w)&&
          valid_military_service(c,w->tick),
          "verified desertion failed to preserve service history and real stock");
    check(!military::training_equipment::desert(*w,c,*materials,
              []() noexcept{return true;})&&
          !military::service::enlist(c.military_service,c.id,c.birth_tick,w->tick,1,0,
              []() noexcept{return true;})&&
          c.military_service.terms==1,
          "same-tick reentry or repeated desertion bypassed service finality");
    ++w->tick;
    check(military::service::enlist(c.military_service,c.id,c.birth_tick,w->tick,1,0,
              []() noexcept{return true;})&&
          c.military_service.terms==2&&
          material_tools::assign(materials->tools,tile,c.id)&&
          material_tools::custodians_match_world(materials->tools,*w)&&
          valid_military_service(c,w->tick)&&hides::valid(*materials,w->tick),
          "later controlled reentry invented tool stock or reset service history");
}
} // namespace genesis::lab::military_exit_cases
