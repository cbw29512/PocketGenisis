#include "../tools/lab_full_profile.hpp"
#include "../storage/lab_full_checkpoint.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace c=genesis::storage::lab_full_checkpoint;
static void check(bool ok,const char* why){
    if(!ok)throw std::runtime_error(why);
}
template<class F>static void rejects(F f,const char* why){
    try{f();}catch(const std::exception&){return;}
    throw std::runtime_error(why);
}
static void pending_garden_checkpoint(){
    auto created=std::make_unique<integrated::Simulation>();
    check(created->create(73),"pending Garden fixture founding rejected");
    check(created->configure_cadence(60),"pending Garden fixture cadence rejected");
    auto state=std::make_unique<integrated::State>(created->state());
    auto& world=state->world;
    world.tick=20*ticks_per_year;
    const auto sanctuary_x=state->garden.sanctuary.x;
    const auto sanctuary_y=state->garden.sanctuary.y;

    Citizen adult_child{};
    adult_child.id=3;adult_child.parent1=1;adult_child.parent2=2;
    adult_child.birth_tick=1;
    adult_child.x=static_cast<std::uint16_t>(sanctuary_x+1);
    adult_child.y=sanctuary_y;
    adult_child.health=100;adult_child.lifespan_years=70;adult_child.action=Action::idle;
    Citizen minor_child{};
    minor_child.id=4;minor_child.parent1=1;minor_child.parent2=2;
    minor_child.birth_tick=world.tick;
    minor_child.x=sanctuary_x;minor_child.y=sanctuary_y;
    minor_child.health=100;minor_child.lifespan_years=70;minor_child.action=Action::idle;
    world.descendants[0]=adult_child;world.descendants[1]=minor_child;
    world.descendant_count=2;world.next_citizen_id=5;
    check(garden::complete_integrated_tick(world,state->garden),
          "pending Garden children could not be reconciled");
    check(state->garden.pending_count==1&&state->garden.pending[0].id==4&&
          state->garden.sanctuary.phase==founder_policy::Phase::observing,
          "Garden did not retain only the minor child in its pending queue");

    // Preserve a successful mortal first discovery in the same composite save.
    auto& knowledge=state->knowledge;
    const auto fire_bit=discovery::tech_bit(discovery::fire);
    const auto year=world.tick/discovery::normal_cadence;
    knowledge.community_count=1;knowledge.next_community=2;
    auto& community=knowledge.communities[0];
    community.id=1;community.contributors_year=year+1;community.contributors=1;
    const auto annual=annual_research::resolve(
        community.annual[discovery::fire],year,5,{5000,0,1,true,true},0);
    check(annual.outcome==annual_research::Outcome::advanced,
          "first-discovery research fixture failed");
    knowledge.holder_count=1;
    knowledge.holders[0].id=3;
    knowledge.holders[0].known=fire_bit;
    knowledge.holders[0].community=0;
    knowledge.holders[0].contributed_year=year+1;
    knowledge.first[discovery::fire]={world.tick,3};
    knowledge.founder_archive=fire_bit;
    knowledge.attempts=1;knowledge.successes=1;
    check(integrated::valid(*state),"pending Garden and archive state failed integration validation");

    auto source=std::make_unique<integrated::Simulation>();
    check(source->restore(*state,{}),"integrated source rejected pending Garden state");
    const auto bytes=c::encode(source->state());
    auto snapshot=c::decode(bytes);
    auto resumed=std::make_unique<integrated::Simulation>();
    check(c::install(*resumed,*snapshot),"full checkpoint rejected pending Garden state");
    check(c::encode(resumed->state())==bytes,"pending Garden full checkpoint did not round-trip");
    check(resumed->state().garden.pending_count==1&&
          resumed->state().garden.pending[0].id==4&&
          resumed->state().garden.pending[0].adulthood_tick==world.tick+garden::adulthood_age_ticks,
          "full checkpoint lost pending adulthood state");
    check(resumed->state().knowledge.founder_archive==fire_bit&&
          resumed->state().knowledge.first[discovery::fire].founder==3,
          "full checkpoint lost the permanent mortal-discovery archive");
    for(unsigned i=0;i<80;++i){
        check(source->step(60),"uninterrupted pending Garden continuation failed");
        check(resumed->step(60),"restored pending Garden continuation failed");
        if(i%10==0)
            check(c::encode(source->state())==c::encode(resumed->state()),
                  "pending Garden or discovery archive diverged after restart");
    }
}
int main(){
    try{
        pending_garden_checkpoint();
        auto uninterrupted=std::make_unique<integrated::Simulation>();
        check(uninterrupted->create(47),"full checkpoint fixture founding rejected");
        check(garden::valid_for_world(uninterrupted->state().world,uninterrupted->state().garden),
              "new world did not initialize a valid Garden sanctuary");
        check(uninterrupted->state().garden.sanctuary.columns==1&&
              uninterrupted->state().garden.sanctuary.rows==1,
              "Garden footprint is not the approved single tile");
        for(unsigned i=0;i<600;++i)
            check(uninterrupted->step(60),"full checkpoint fixture step failed");
        check(integrated::valid(uninterrupted->state()),"source integrated state invalid");
        check(uninterrupted->state().garden.next_birth_id==
              uninterrupted->state().world.next_citizen_id,
              "Garden birth cursor did not reconcile with world identity");
        check(uninterrupted->state().garden.archive_count_seen==
              uninterrupted->state().world.archive_count,
              "Garden archive cursor did not reconcile with world history");
        const auto bytes=c::encode(uninterrupted->state());
        check(bytes.size()<c::limit,"full checkpoint exceeded its bounded size");
        auto snapshot=c::decode(bytes);
        check(c::valid(*snapshot),"decoded full checkpoint failed validation");
        auto resumed=std::make_unique<integrated::Simulation>();
        check(c::install(*resumed,*snapshot),"fresh simulation rejected full checkpoint");
        check(c::encode(resumed->state())==bytes,"full checkpoint did not round-trip exactly");
        check(resumed->state().garden.sanctuary.x==uninterrupted->state().garden.sanctuary.x&&
              resumed->state().garden.sanctuary.y==uninterrupted->state().garden.sanctuary.y&&
              resumed->state().garden.sanctuary.phase==uninterrupted->state().garden.sanctuary.phase,
              "Garden sanctuary or phase changed across full checkpoint restore");
        auto damaged=bytes;damaged.back()^=1;
        rejects([&]{(void)c::decode(damaged);},"full checkpoint CRC corruption accepted");
        damaged=bytes;damaged.pop_back();
        rejects([&]{(void)c::decode(damaged);},"truncated full checkpoint accepted");
        for(unsigned i=0;i<240;++i){
            check(uninterrupted->step(60),"uninterrupted continuation failed");
            check(resumed->step(60),"restored continuation failed");
            if(i%20==0)
                check(c::encode(uninterrupted->state())==c::encode(resumed->state()),
                      "restored full-engine state diverged from uninterrupted execution");
        }
        check(!c::install(*resumed,*snapshot),"simulation accepted a second restore");
        std::cout<<"PASS complete full-engine checkpoint and deterministic resume\n";
        return 0;
    }catch(const std::exception& e){
        std::cerr<<"FAIL full-engine checkpoint: "<<e.what()<<'\n';
        return 1;
    }
}
