#pragma once
// A bounded service/custody lifecycle fixture, not autonomous enlistment.
#include "../core/military_training_equipment.hpp"
#include <memory>
#include <stdexcept>

namespace genesis::lab::military_demobilization_cases {
inline void verify(){
    const auto check=[](bool ok,const char* message) {
        if(!ok)throw std::runtime_error(message);
    };
    // Controlled active service only: canonical runtime admission stays shut.
    // Exercise the real service, physical stone, and named custody owners.
    auto w=std::make_unique<World>();
    w->tick=20*ticks_per_year;w->descendant_count=1;w->next_citizen_id=4;
    auto& c=w->descendants[0];c.id=3;c.health=100;c.x=1;c.y=1;
    const auto tile=unsigned(c.y)*width+c.x;
    auto material=std::make_unique<hides::Store>();
    auto& stone=w->tiles[tile].stone;stone=1;
    check(military::service::enlist(c.military_service,c.id,c.birth_tick,
          w->tick,1,0,[]() noexcept{return true;})&&
          !military::service::runtime_admitted(c.military_service)&&
          material_tools::craft(material->tools,tile,stone)&&!stone&&
          material_tools::assign(material->tools,tile,c.id)&&
          material_tools::custodians_match_world(material->tools,*w)&&
          valid_military_service(c,w->tick)&&hides::valid(*material,w->tick),
          "staged actual service and conserved local material setup");
    const auto before=c.military_service;
    const auto wear=material->tools.remaining[tile];
    check(!military::training_equipment::demobilize(*w,c,*material,
              []() noexcept{return false;})&&
          c.military_service.status==before.status&&
          !c.military_service.ended&&material->tools.custodian[tile]==c.id&&
          material->tools.active_custodies==1,
          "unauthorized discharge changed active status or named custody");
    auto forged=std::make_unique<hides::Store>(*material);
    forged->tools.crafted=0;
    check(!hides::valid(*forged,w->tick)&&
          !military::training_equipment::demobilize(*w,c,*forged,
              []() noexcept{return true;})&&
          forged->tools.custodian[tile]==c.id&&
          c.military_service.status==military::service::Status::active,
          "invalid production source could discharge a real soldier");
    forged->tools.crafted=1;
    forged->tools.custodian[tile]=4; // financially valid, but no live owner
    check(hides::valid(*forged,w->tick)&&
          !material_tools::custodians_match_world(forged->tools,*w)&&
          !military::training_equipment::demobilize(*w,c,*forged,
              []() noexcept{return true;})&&
          forged->tools.custodian[tile]==4&&
          c.military_service.status==military::service::Status::active,
          "ghost military custodian triggered partial or forged discharge");
    forged.reset();
    check(military::training_equipment::demobilize(*w,c,*material,
              []() noexcept{return true;})&&
          c.military_service.status==military::service::Status::demobilized&&
          c.military_service.ended==w->tick&&
          !material->tools.active_custodies&&!material->tools.custodian[tile]&&
          material->tools.remaining[tile]==wear&&
          material_tools::custodians_match_world(material->tools,*w)&&
          valid_military_service(c,w->tick)&&hides::valid(*material,w->tick)&&
          civilian_work_available(c,w->tick),
          "qualified discharge did not atomically release conserved equipment");
    check(!military::training_equipment::demobilize(*w,c,*material,
              []() noexcept{return true;})&&
          material_tools::available(material->tools,tile,stone)&&
          !material->tools.active_custodies&&
          material->tools.remaining[tile]==wear&&
          material->tools.used==0&&hides::valid(*material,w->tick),
          "discharged service locked civilian tools or spent twice");
}
} // namespace genesis::lab::military_demobilization_cases
