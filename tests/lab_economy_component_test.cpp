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
static void check_polluted_drink_exposure(){
    auto w=std::make_unique<World>();
    auto waste=std::make_unique<pollution::Ledger>();
    w->tick=59;w->descendant_count=1;w->next_citizen_id=4;
    w->surface_rules=physical_surface_rules_id;
    auto& c=w->descendants[0];c.id=3;c.health=100;c.x=1;c.y=1;
    c.thirst=20;c.diseases[0].resistance=0;
    const unsigned tile=width+1;
    auto& source=w->tiles[tile];source.surface=Surface::land;source.water_body_id=0;
    source.water=4;
    {
        pollution_exposure::Scope scope{*w,*waste,nullptr};
        check(consume_resource(*w,c,1,1,true),"clean drink debit");
        ++w->tick;
        check(!pollution_exposure::present(*w),"clean water must not create pollution exposure");
    }
    w->tick=59;waste->burden[tile]=3;
    {
        founder_policy::Sanctuary sanctuary{};
        sanctuary.x=1;sanctuary.y=1;sanctuary.columns=1;sanctuary.rows=1;
        pollution_exposure::Scope scope{*w,*waste,&sanctuary};
        check(consume_resource(*w,c,1,1,true),"sanctuary fixture debit");
        ++w->tick;
        check(!pollution_exposure::present(*w),"sanctuary exposure rejected");
    }
    w->tick=59;
    {
        pollution_exposure::Scope scope{*w,*waste,nullptr};
        check(consume_resource(*w,c,1,1,true),"actual polluted water debit");
        ++w->tick;
        const auto observed=pollution_exposure::get(*w,2,c);
        check(observed.actor==3&&observed.tile==tile&&observed.burden==3&&
              observed.before==2&&observed.after==1,"exact polluted drink provenance");
        bool seeded=false;
        for(std::uint64_t seed=0;seed<100000;++seed){
            Rng rng{seed};std::uint32_t roll{};
            rng.bounded(disease_introduction::faces,roll);
            if(roll<100){w->streams[disease_events].state=seed;seeded=true;break;}
        }
        check(seeded,"deterministic disease fixture roll");
        advance_diseases(*w,true);
        check(c.diseases[0].illness==disease_rules[0].duration&&
              !c.diseases[1].illness&&waste->burden[tile]==3&&source.water==1,
              "shared fictional water strain exposure without stock mutation");
    }
    check(!pollution_exposure::present(*w),"transient exposure cannot leak across ticks");
}
static void check_reserve_access(){
    auto w=std::make_unique<World>();
    construction::State sites{};
    storage::State reserve{};
    auto& site=sites.sites[construction::store];
    site.stage=construction::Stage::complete;site.tile=width+1;
    w->surface_rules=physical_surface_rules_id;
    Citizen provider{},recipient{};
    provider.id=3;provider.x=1;provider.y=1;
    recipient.id=4;recipient.x=2;recipient.y=1;
    recipient.hunger=20;recipient.action=Action::idle;
    w->tiles[site.tile].surface=Surface::land;
    w->tiles[width+2].surface=Surface::river;
    reserve.balance=1;reserve.deposited=1;
    check(storage::batches::add(reserve.lots,100),"reserve fixture lot");
    const storage::ReserveFood policy{sites,reserve};
    check(!policy(*w,recipient,provider)&&reserve.balance==1,
          "water endpoint received reserve food");
    w->tiles[width+2].surface=Surface::land;
    founder_policy::Sanctuary sanctuary{};
    sanctuary.x=2;sanctuary.y=1;sanctuary.columns=1;sanctuary.rows=1;
    w->movement_sanctuary=&sanctuary;
    check(!policy(*w,recipient,provider)&&reserve.balance==1,
          "Eden endpoint received communal reserve food");
    w->movement_sanctuary=nullptr;
    w->tiles[site.tile].surface=Surface::river;
    check(!policy(*w,recipient,provider)&&storage::allow_portable_food(*w,provider,policy),
          "inaccessible reserve suppressed local gathering");
    w->tiles[site.tile].surface=Surface::land;
    check(policy(*w,recipient,provider)&&reserve.balance==0&&
          reserve.withdrawn==1&&reserve.assisted==1&&storage::valid(reserve),
          "accessible assisted meal did not reconcile");
}
static void check_enclosure_operating_effects(){
    auto w=std::make_unique<World>();
    auto animals=std::make_unique<livestock::State>();
    construction::State sites{};
    auto& pen=sites.sites[construction::enclosure];
    pen.tile=width+1;pen.stage=construction::Stage::building;
    w->surface_rules=physical_surface_rules_id;
    auto& stock=w->tiles[pen.tile];
    stock.surface=Surface::land;stock.water_body_id=0;
    stock.food=80;stock.water=80;
    animals->groups[0].count=1;animals->groups[0].captured=1;
    w->tick=wildlife::original_cadence.feeding;
    livestock::pulse(*w,sites,*animals);
    check(!animals->last_pulse&&stock.food==80&&stock.water==80,
          "unfinished enclosure cannot operate");
    pen.stage=construction::Stage::complete;stock.surface=Surface::river;
    livestock::pulse(*w,sites,*animals);
    check(!animals->last_pulse&&stock.food==80&&stock.water==80,
          "inaccessible enclosure cannot operate");
    stock.surface=Surface::land;
    founder_policy::Sanctuary sanctuary{};
    sanctuary.x=1;sanctuary.y=1;sanctuary.columns=1;sanctuary.rows=1;
    w->movement_sanctuary=&sanctuary;
    livestock::pulse(*w,sites,*animals);
    check(!animals->last_pulse&&stock.food==80&&stock.water==80,
          "Eden enclosure cannot operate");
    w->movement_sanctuary=nullptr;
    livestock::pulse(*w,sites,*animals);
    check(animals->last_pulse==w->tick&&animals->groups[0].count==1&&
          stock.food==79&&stock.water==79&&animals->organic.feed==1&&
          livestock::valid(*animals),"completed enclosure pays actual feed cost");
    w->tick+=wildlife::original_cadence.feeding;
    stock.food=0;stock.water=0;
    livestock::pulse(*w,sites,*animals);
    check(!animals->groups[0].count&&animals->groups[0].deaths==1&&
          livestock::valid(*animals),"enclosure does not prevent starvation");
}
static void check_independent_enclosures(){
    auto w=std::make_unique<World>();
    auto animals=std::make_unique<livestock::State>();
    construction::State sites{};
    w->surface_rules=physical_surface_rules_id;
    for(unsigned i=0;i<construction::enclosure_count;++i){
        auto& pen=sites.sites[construction::enclosure_slot(i)];
        pen.stage=construction::Stage::complete;
        pen.tile=static_cast<std::uint16_t>(width+1+10*i);
        auto& stock=w->tiles[pen.tile];
        stock.surface=Surface::land;stock.water_body_id=0;
        stock.food=80;stock.water=80;
        auto& local=livestock::local_state(*animals,i);
        local.groups[0].count=1;local.groups[0].captured=1;
    }
    w->tick=wildlife::original_cadence.feeding;
    livestock::pulse(*w,sites,*animals);
    check(livestock::population(*animals)==construction::enclosure_count&&
          animals->organic.feed==construction::enclosure_count&&
          !animals->organic.produced&&!manure::stored(animals->organic),
          "separate odd feed remainders cannot teleport manure");
    w->tick+=wildlife::original_cadence.feeding;
    livestock::pulse(*w,sites,*animals);
    for(unsigned i=0;i<construction::enclosure_count;++i)
        check(manure::local_balance(animals->organic,i)==1&&
              manure::local_feed(animals->organic,i)==2,"independent manure ownership");
    const auto second=construction::enclosure_slot(1);
    auto& dry=w->tiles[sites.sites[second].tile];
    dry.food=0;dry.water=0;
    w->tick+=wildlife::original_cadence.feeding;
    livestock::pulse(*w,sites,*animals);
    check(!livestock::local_state(*animals,1).groups[0].count&&
          animals->groups[0].count==1&&
          livestock::population(*animals)==construction::enclosure_count-1&&
          livestock::valid(*animals)&&livestock::valid_sites(*w,sites,*animals),
          "one local shortage does not consume another herd or reserve");
    sites.sites[second].stage=construction::Stage::building;
    check(!livestock::valid_sites(*w,sites,*animals),"uncompleted pen cannot retain history");
}
static void check_full_cargo_capacity(){
    auto book=std::make_unique<manure::cargo::Book>();
    for(unsigned i=0;i<manure::cargo::slots;++i)
        check(manure::cargo::add(*book,3+i,manure::carry_capacity,manure::carry_capacity),
              "live population capacity must support individual cargo");
    check(manure::cargo::valid(*book,manure::carry_capacity)&&
          manure::cargo::total(*book)==manure::cargo::slots*manure::carry_capacity&&
          !manure::cargo::add(*book,3+manure::cargo::slots,1,manure::carry_capacity),
          "full cargo capacity and overflow");
    check(manure::cargo::spend(*book,3+manure::cargo::slots-1)&&
          manure::cargo::held(*book,3+manure::cargo::slots-1)==manure::carry_capacity-1,
          "binary search reaches final owner");
}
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
        check_enclosure_operating_effects();
        check_independent_enclosures();
        check_full_cargo_capacity();
        check_cargo_drop_batch();
        check_reserve_access();
        check_polluted_drink_exposure();
#ifdef PG_CARGO_FIXTURE_ONLY
        std::cout<<"PASS unified fertilizer cargo capacity and death reconciliation\n";
        return 0;
#endif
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
