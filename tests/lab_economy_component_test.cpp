#include "../tools/lab_full_profile.hpp"
#include "../storage/lab_economy_component.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace c=genesis::storage::lab_economy;
static void check(bool ok,const char* why){
    if(!ok)throw std::runtime_error(why);
}
template<class F>static void rejects(F f,const char* why){
    try{f();}catch(const std::exception&){return;}
    throw std::runtime_error(why);
}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
static void check_cargo_drop_batch(){
    auto w=std::make_unique<World>();
    w->tick=10;
    auto s=std::make_unique<manure::Store>();
    s->feed=8;s->produced=4;
    check(manure::cargo::add(s->cargoes,3,2,manure::carry_capacity)&&
          manure::cargo::add(s->cargoes,4,2,manure::carry_capacity),
          "cargo fixture admission");
    w->archive_count=1;
    auto& first=w->archive[0];
    first.citizen.id=3;first.citizen.x=1;first.citizen.y=1;first.death_tick=w->tick;
    const auto tile=construction::location(first.citizen);
    check(!manure::reconcile_carrier(*w,*s),"missing second death accepted");
    check(s->lost==0&&s->pollution.burden[tile]==0&&s->cargoes.count==2&&
          manure::valid(*s),"failed batch changed inventory");
    w->archive_count=2;
    w->archive[1]=first;w->archive[1].citizen.id=4;
    check(manure::reconcile_carrier(*w,*s)&&s->lost==4&&
          s->pollution.burden[tile]==4&&s->cargoes.count==0&&manure::valid(*s),
          "same-tile death batch did not conserve cargo");
    check(manure::reconcile_carrier(*w,*s)&&s->lost==4,
          "repeat reconciliation duplicated cargo loss");
}
#endif
int main(){
    try{
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        check_cargo_drop_batch();
#endif
        auto sim=std::make_unique<integrated::Simulation>();
        check(sim->create(41),"economy fixture founding rejected");
        for(unsigned i=0;i<12;++i)check(sim->step(60),"economy fixture step failed");
        const auto bytes=c::encode(sim->state());
        auto snapshot=c::decode(bytes,sim->state().world);
        auto restored=std::make_unique<integrated::State>();
        restored->world=sim->state().world;
        c::install(*restored,*snapshot);
        check(c::encode(*restored)==bytes,"economy component did not round-trip");
        auto damaged=bytes;damaged.back()^=1;
        rejects([&]{(void)c::decode(damaged,sim->state().world);},
                "economy CRC corruption accepted");
        damaged=bytes;damaged.pop_back();
        rejects([&]{(void)c::decode(damaged,sim->state().world);},
                "truncated economy component accepted");
        auto foreign=std::make_unique<World>(sim->state().world);
        ++foreign->tick;
        rejects([&]{(void)c::decode(bytes,*foreign);},
                "economy component accepted a foreign world tick");
        auto invalid=std::make_unique<integrated::State>();
        invalid->world=sim->state().world;
        c::install(*invalid,*snapshot);
        invalid->animals.groups[0].count=livestock::capacity+1;
        rejects([&]{(void)c::encode(*invalid);},
                "invalid livestock count crossed the economy boundary");
        std::cout<<"PASS full-engine economy component persistence\n";
        return 0;
    }catch(const std::exception& e){
        std::cerr<<"FAIL economy component: "<<e.what()<<'\n';
        return 1;
    }
}
