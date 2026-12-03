#define PG_ANNUAL_WORLD_EVENT_PROBE
#define PG_LAB_DISEASE_EVIDENCE
#include "../core/disease.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
using namespace genesis;
namespace a=annual_world;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct Capture {
    DiseaseRollEvidence roll{};
    unsigned count{};
    static void receive(void* context,const DiseaseRollEvidence& e) noexcept {
        auto& c=*static_cast<Capture*>(context);c.roll=e;++c.count;
    }
};
int main(){
    try{
        std::uint64_t seed=0;
        a::Event e{};
        for(;seed<1000000;++seed){
            e=a::schedule(seed,20);
            if(std::string(a::selected(e.roll).id)=="disease_decline"&&
               e.tick>19*ticks_per_year+120&&
               std::string(a::selected(a::schedule(seed,19).roll).id)!="disease_decline"&&
               std::string(a::selected(a::schedule(seed,21).roll).id)!="disease_decline")break;
        }
        check(seed<1000000,"find real event seed");
        std::uint64_t rng_seed=0;
        for(;rng_seed<100000;++rng_seed){
            Rng rng{rng_seed};std::uint32_t roll{};rng.bounded(10000,roll);
            if(roll>=1900&&roll<2000)break;
        }
        check(rng_seed<100000,"find discriminating actual draw");
        auto world=std::make_unique<World>();
        // Same draw, same resistance and same local contact, changing only
        // whether the annual event is active. Avoid environmental gate pulses.
        const auto before=(e.tick-1)/60*60;
        const auto inside=(e.tick+59)/60*60;
        const auto after=(a::expiry_tick(e)+59)/60*60;
        std::uint64_t final_rng=0;
        for(unsigned i=0;i<3;++i){
            initialize(*world,seed);
            auto& w=*world;
            w.tick=i==0?before:i==1?inside:after;
            if(w.tick%3600==0)w.tick=i==0?w.tick-60:w.tick+60;
            w.descendant_count=2;w.next_citizen_id=5;
            for(unsigned j=0;j<2;++j){
                auto& c=w.descendants[j];c.id=3+j;c.birth_tick=1;
                c.x=50+j;c.y=30;c.health=100;c.hunger=c.thirst=0;
                c.diseases[0].resistance=0;
            }
            w.descendants[0].diseases[0].illness=6;
            w.streams[disease_events].state=rng_seed;
            Capture captured{};
            disease_roll_sink_context=&captured;disease_roll_sink=Capture::receive;
            advance_diseases(w,true);
            disease_roll_sink=nullptr;disease_roll_sink_context=nullptr;
            const auto& roll=captured.roll;
            check(captured.count==1&&roll.kind==DiseaseRollKind::contact_exposure&&roll.id==4,
                  "one real exposure only");
            check(roll.base_chance==2000&&roll.chance==(i==1?1900u:2000u)&&
                  roll.modifier_percent==(i==1?95u:100u),"actual threshold follows timer");
            check(roll.success==(i!=1)&&bool(w.descendants[1].diseases[0].illness)==(i!=1),
                  "real infection outcome");
            if(!i)final_rng=w.streams[disease_events].state;
            else check(final_rng==w.streams[disease_events].state,"same RNG budget");
        }
        std::cout<<"PASS: annual disease decline changes actual exposure odds and expires\n";
        return 0;
    }catch(const std::exception& ex){
        disease_roll_sink=nullptr;disease_roll_sink_context=nullptr;
        std::cerr<<"FAIL "<<ex.what()<<'\n';return 1;
    }
}
