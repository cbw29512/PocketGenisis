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
    // Genealogy requires mortal birth at or after parental adulthood.
    // Replay the annual event scheduler at its own deterministic dates too;
    // jumping only the world clock would leave the event checkpoint at year 0.
    for(std::uint64_t year=1;year<=18;++year){
        world.tick=(year-1)*ticks_per_year+1;
        exceptional::Event event{};
        check(exceptional::advance(world,state->falls,event),
              "annual world-event schedule did not initialize");
        world.tick=state->falls.scheduled.tick;
        check(exceptional::advance(world,state->falls,event),
              "annual world-event schedule did not execute");
    }
    world.tick=18*ticks_per_year+1;
    exceptional::Event current_year_event{};
    check(exceptional::advance(world,state->falls,current_year_event),
          "year-19 world-event schedule did not bind");
    check(exceptional::valid(state->falls,world.tick),
          "annual world-event state is inconsistent at the checkpoint tick");
    const auto sanctuary_x=state->garden.sanctuary.x;
    const auto sanctuary_y=state->garden.sanctuary.y;
    Citizen minor_child{};
    minor_child.id=3;minor_child.parent1=1;minor_child.parent2=2;
    minor_child.birth_tick=world.tick;
    minor_child.x=sanctuary_x;minor_child.y=sanctuary_y;
    minor_child.health=100;minor_child.lifespan_years=70;minor_child.action=Action::idle;
    world.descendants[0]=minor_child;
    world.descendant_count=1;world.next_citizen_id=4;
    check(garden::complete_integrated_tick(world,state->garden),
          "pending Garden child could not be reconciled");
    check(state->garden.pending_count==1&&state->garden.pending[0].id==3&&
          state->garden.pending[0].adulthood_tick==world.tick+garden::adulthood_age_ticks&&
          state->garden.sanctuary.phase==founder_policy::Phase::founding,
          "Garden did not retain the minor child and adulthood boundary");
    const auto& pending=*state;
    check(pending.founding.accepted&&pending.founding.report.accepted&&
          pending.founding.report.valid_data,"pending Garden fixture lost founding admission");
    check(pending.world.seed==pending.founding.accepted_seed,
          "pending Garden fixture seed differs from founding admission");
    check(valid_population(world),"pending Garden fixture population is invalid");
    check(terrain_probe::valid(pending.terrain),"pending Garden terrain state is invalid");
    check(hydrology::valid(pending.drainage,pending.terrain),
          "pending Garden hydrology state is invalid");
    check(terrain_resources::valid(pending.minerals),
          "pending Garden mineral state is invalid");
    check(wildlife::valid(pending.wild),"pending Garden wildlife state is invalid");
    check(freshwater::valid_for_world(pending.fish,world,pending.drainage),
          "pending Garden freshwater state is invalid");
    check(multi_field::valid(pending.farms),"pending Garden farm state is invalid");
    check(livestock::valid(pending.animals),"pending Garden livestock state is invalid");
    check(terrain_surface::valid(world,pending.terrain,pending.drainage),
          "pending Garden physical surface state is invalid");
    check(garden::valid_for_world(world,pending.garden),
          "pending Garden sanctuary state is invalid");
    check(storage::valid(pending.reserve),"pending Garden reserve state is invalid");
    check(cooking::valid(pending.cooked),"pending Garden cooking state is invalid");
    check(settlement::valid(pending.home),"pending Garden settlement state is invalid");
    check(irrigation::valid(pending.water),"pending Garden irrigation state is invalid");
    check(discovery::records_valid(world,pending.knowledge),
          "pending Garden discovery records are invalid");
    check(discovery::founder_archive_valid(pending.knowledge),
          "pending Garden Founder archive is invalid");
    check(integrated::valid(*state),"pending Garden state failed integration validation");

    auto source=std::make_unique<integrated::Simulation>();
    check(source->restore(*state,{}),"integrated source rejected pending Garden state");
    const auto bytes=c::encode(source->state());
    auto snapshot=c::decode(bytes);
    auto resumed=std::make_unique<integrated::Simulation>();
    check(c::install(*resumed,*snapshot),"full checkpoint rejected pending Garden state");
    check(c::encode(resumed->state())==bytes,"pending Garden full checkpoint did not round-trip");
    check(resumed->state().garden.pending_count==1&&
          resumed->state().garden.pending[0].id==3&&
          resumed->state().garden.pending[0].adulthood_tick==world.tick+garden::adulthood_age_ticks,
          "full checkpoint lost pending adulthood state");
    for(unsigned i=0;i<80;++i){
        check(source->step(60),"uninterrupted pending Garden continuation failed");
        check(resumed->step(60),"restored pending Garden continuation failed");
        if(i%10==0)
            check(c::encode(source->state())==c::encode(resumed->state()),
                  "pending Garden state diverged after restart");
    }
}
int main(){
    try{
        // Exercise all configured maxima without allocating a fictitious
        // fully populated world or adding synthetic simulation history.
        std::size_t sum=0;
        for(std::size_t i=0;i<c::component_limits.size();++i){
            const auto n=c::component_limits[i];
            c::require_component_length(i,n);
            rejects([&]{c::require_component_length(i,n+1);},"component maximum exceeded");
            rejects([&]{c::require_component_length(i,0);},"empty component accepted");
            sum=c::add_payload(sum,n);
        }
        check(sum==c::payload_limit&&
              c::checked_envelope_size(c::normal_envelope_bytes-4,sum)==c::normal_limit&&
              c::checked_envelope_size(c::archive_envelope_bytes-4,sum)==c::limit,
              "derived component maxima do not fit both envelopes");
        rejects([&]{(void)c::checked_envelope_size(c::archive_envelope_bytes-4,sum+1);},
                "composite maximum exceeded");
        std::cout<<"Checkpoint wire budget: normal="<<c::normal_limit
                 <<" archive="<<c::limit<<" bytes\n";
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
        // Recompute the outer CRC so the actual component budget must
        // reject this oversized declaration, not the checksum gate.
        damaged=bytes;
        constexpr auto first_length=c::normal_envelope_bytes-4-4*c::component_count;
        storage::Writer length;
        length.field(static_cast<std::uint32_t>(c::component_limits[0]+1));
        std::copy(length.bytes.begin(),length.bytes.end(),damaged.begin()+first_length);
        storage::Writer checksum;checksum.field(storage::crc32(damaged,damaged.size()-4));
        std::copy(checksum.bytes.begin(),checksum.bytes.end(),damaged.end()-4);
        rejects([&]{(void)c::decode(damaged);},"oversized component declaration accepted");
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
