#define PG_LAB_SPECTRUM_EXPERIMENT
#include "../tools/lab_full_statistics.hpp"
#include "../tools/lab_spectrum_evidence.hpp"
#include "../core/annual_world_policy.hpp"
#include "../core/wartime_escalation_magnitude.hpp"
#include "../core/personal_event_opportunity.hpp"
#include "../storage/lab_full_checkpoint.hpp"
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string_view>

using namespace genesis;
namespace spectrum=event_spectrum;
namespace checkpoint=storage::lab_full_checkpoint;
namespace full_engine=::genesis::lab::full_engine;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
static std::uint64_t seed_for(unsigned face){
    for(std::uint64_t seed=1;seed<100000;++seed)
        if(spectrum::schedule(seed,1).face==face)return seed;
    throw std::runtime_error("could not find deterministic spectrum fixture");
}
int main(){
    try{
        static_assert(!annual_policy::legacy_meteor_enabled);
        static_assert(storage::annual_event_component::rules==1+annual_policy::version);
        static_assert(annual_policy::version==spectrum::rules_version);
        // Enumerate latent triples with unneeded dice suppressed.
        namespace magnitude=military::wartime_magnitude;
        unsigned none=0,fizzle=0,local=0,worldwide=0,maximum=0;
        for(unsigned w=1;w<=1000;++w)for(unsigned l=1;l<=10;++l)
            for(unsigned g=1;g<=10;++g){
                const auto r=magnitude::classify(w,w==1?l:0,w==1&&l==10?g:0);
                none+=r.scope==magnitude::Scope::none;
                fizzle+=r.scope==magnitude::Scope::fizzle;
                local+=r.scope==magnitude::Scope::local;
                worldwide+=r.scope==magnitude::Scope::worldwide;
                maximum+=r.scope==magnitude::Scope::worldwide&&r.global_face==10;
            }
        check(none==99900&&fizzle==10&&local==81&&worldwide==9&&maximum==1,
              "exact hierarchical wartime opportunity budget");
        check(magnitude::classify(2,1).scope==magnitude::Scope::invalid&&
              magnitude::classify(1,2,10).scope==magnitude::Scope::invalid&&
              magnitude::classify(1,10).scope==magnitude::Scope::invalid,
              "reject extra and missing conditional dice");
        check(magnitude::evaluate(47,1,false,true).scope==magnitude::Scope::invalid&&
              magnitude::evaluate(47,1,true,false).scope==magnitude::Scope::invalid,
              "no nuclear opportunity without war and verified capability");
        for(std::uint64_t seed=1;seed<=1000;++seed){
            const auto a=magnitude::evaluate(seed,1,true,true);
            const auto b=magnitude::evaluate(seed,ticks_per_year,true,true);
            check(a.scope==b.scope&&a.world_face==b.world_face&&
                  a.local_face==b.local_face&&a.global_face==b.global_face,
                  "same world-year cannot reroll through another war or tick");
        }
        namespace personal=personal_event_opportunity;
        unsigned personal_wins=0;
        for(unsigned face=1;face<=personal::faces;++face)
            personal_wins+=personal::classify(true,face).accepted;
        check(personal_wins==10,"provisional one optional opportunity per ten eligible Pixel-years");
        check(!personal::evaluate(47,3,1,false).eligible&&
              !personal::evaluate(47,2,1,true).eligible&&
              !personal::evaluate(47,3,0,true).eligible&&
              !personal::classify(true,1,100).eligible&&
              !personal::classify(true,1,0).accepted,
              "ineligible and guaranteed opportunities refused");
        const auto pa=personal::evaluate(47,3,1,true);
        const auto pb=personal::evaluate(47,3,1,true);
        check(pa.eligible&&pa.roll==pb.roll&&pa.accepted==pb.accepted,
              "optional personal opportunity replays without reroll");
        // The production weather cache and ecology consumers use the same
        // policy as the statistics, including starts and expiry boundaries.
        const auto seed=seed_for(993);
        const auto p=spectrum::schedule(seed,1);
        regional_weather::Cache weather{seed};
        spectrum::RateCache expected;
        for(const auto tick:{p.tick-1,p.tick,p.tick+ticks_per_year-1,p.tick+ticks_per_year}){
            check(spectrum::same_rates(weather.annual_rates(tick),expected.at(seed,tick)),
                  "weather disagrees with selected spectrum");
            check(spectrum::same_rates(annual_policy::rates_at(seed,tick),expected.at(seed,tick)),
                  "producer rates disagree with weather");
        }
        check(weather.annual_rates(p.tick).food==105,"mapped weather opportunity not activated");
        // Face 1000 used to deliver meteoritic iron. The spectrum has no
        // qualified artifact mechanic; no reward or damage may be invented.
        auto world=std::make_unique<World>();
        world->seed=seed_for(1000);
        world->tick=spectrum::schedule(world->seed,1).tick;
        auto falls=std::make_unique<exceptional::State>();
        exceptional::Event event{};
        check(exceptional::advance(*world,*falls,event),"reserved face evaluation failed");
        check(event.kind==exceptional::Kind::none&&!falls->events&&!falls->delivered&&
              !falls->food_lost&&!falls->wood_lost&&falls->evaluated_year==1,
              "reserved discovery produced a legacy meteor");
        std::ostringstream chronicle;
        full_engine::write_spectrum_event_header(chronicle);
        check(full_engine::write_spectrum_event(chronicle,*world,*falls),
              "reserved event missing from Chronicle");
        check(chronicle.str().find("A Secret from the Stars")!=std::string::npos&&
              chronicle.str().find("reserved_no_effect")!=std::string::npos&&
              chronicle.str().find("meteor_fragment")==std::string::npos,
              "Chronicle falsely reported legacy meteor");
        ++world->tick;
        check(!full_engine::write_spectrum_event(chronicle,*world,*falls),
              "event repeated on a later tick");
        --world->tick;
        const auto payload=storage::annual_event_component::encode(*falls,world->seed,world->tick);
        auto restored=std::make_unique<exceptional::State>();
        storage::annual_event_component::decode(payload,world->seed,world->tick,*restored);
        check(storage::annual_event_component::encode(*restored,world->seed,world->tick)==payload,
              "spectrum event component roundtrip changed bytes");
        // Every title is safe in the existing unescaped summary string fields.
        // The catalog writer separately quotes its title column.
        for(unsigned face=1;face<=1000;++face)
            check(spectrum::title(face).find_first_of(",\"\\\r\n")==std::string_view::npos,
                  "spectrum title needs summary escaping");
        auto sim=std::make_unique<integrated::Simulation>();
        check(sim->create(47)&&sim->configure_cadence(60),"spectrum founding failed");
        check((sim->state().laws.mechanic_bits&(std::uint64_t{1}<<13))!=0,
              "spectrum policy missing from rule identity");
        for(unsigned i=0;i<60;++i)check(sim->step(60),"spectrum tick failed");
        const auto bytes=checkpoint::encode(*sim);
        const auto snapshot=checkpoint::decode(bytes);
        auto copy=std::make_unique<integrated::Simulation>();
        check(checkpoint::install(*copy,*snapshot),"spectrum checkpoint restore failed");
        for(unsigned i=0;i<60;++i)
            check(sim->step(60)&&copy->step(60),"spectrum replay step failed");
        check(checkpoint::encode(*sim)==checkpoint::encode(*copy),"spectrum replay diverged");
        const auto row=full_engine::capture(sim->state(),47,0,2,60,"checkpoint");
        const auto actual=spectrum::schedule(sim->state().world.seed,1);
        check(row.world_event_roll==actual.face&&
              std::string_view(row.world_event_selected)==spectrum::title(actual.face),
              "statistics do not identify the selected face");
        std::ostringstream catalog;full_engine::write_event_catalog(catalog);
        check(catalog.str().find("catalog_version,face,title,band")==0,
              "active spectrum exported a legacy catalog");
        std::cout<<"PASS opt-in spectrum policy routing, reserved event safety and deterministic persistence\n";
        return 0;
    }catch(const std::exception& error){
        std::cerr<<"FAIL spectrum policy: "<<error.what()<<'\n';return 1;
    }
}
