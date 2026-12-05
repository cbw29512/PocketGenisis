#define PG_LAB_PERSONALITY_DEVELOPMENT_EXPERIMENT
#include "../tools/lab_full_profile.hpp"
#include "../core/integrated_profile.hpp"
#include "../storage/lab_full_history_segment.hpp"
#include "../core/lifecycle.hpp"
#include "../core/personality_live_candidate.hpp"
#include <iostream>
#include <stdexcept>

using namespace genesis;
namespace d=personality_development;
namespace b=storage::lab_biology;
namespace h=storage::lab_full_history;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
template<class F> static void rejects(F f,const char* why){
    try{f();}catch(const std::exception&){return;}
    throw std::runtime_error(why);
}
int main(){
    try{
        static_assert(b::version==3,"personality requires distinct biology schema");
        auto owner=std::make_unique<World>();auto& w=*owner;
        initialize(w,42);w.tick=1;
        deliver(w,w.founders[0],w.founders[1],true);
        check(w.descendant_count==1,"actual independent Garden birth");
        auto& c=w.descendants[0];
        check(c.birth_personality==c.personality&&!c.personality_sequence,"birth captures initial traits");
        w.tick=2;deliver(w,w.founders[0],w.founders[1],true);
        check(w.descendant_count==2,"second Garden birth");
        w.tick=25*ticks_per_year;
        w.descendants[1].purpose=Purpose::gatherer;
        c.purpose=Purpose::gatherer;c.birth_personality.fill(50);c.personality.fill(50);
        const auto source= d::Exposure{c.id,100,w.tick,1,d::Experience::disaster_survival,100,true,
                                       d::Impact::civilization_shattering};
        const auto refused=[](const d::Receipt&) noexcept{return false;};
        const auto accepted=[](const d::Receipt&) noexcept{return true;};
        check(!d::apply(w,source,73,refused).valid&&!c.personality_sequence&&
              c.personality==c.birth_personality,"rejected evidence does not mutate");
        auto result=d::apply(w,source,73,accepted);
        check(result.valid&&result.applied_delta==10&&c.personality[personality_policy::risk_tolerance]==60,
              "actual candidate updates active trait");
        check(c.birth_personality[personality_policy::risk_tolerance]==50,"immutable birth trait");
        check(!d::apply(w,source,73,accepted).valid,"repeated sequence rejected");
        check(b::valid(w),"valid active state");
        const auto bytes=b::encode(w);
        auto loaded=b::decode(bytes,w.seed,w.tick);
        check(b::encode(*loaded)==bytes,"exact state roundtrip");
        check(loaded->descendants[0].personality==c.personality&&
              loaded->descendants[0].birth_personality==c.birth_personality&&
              loaded->descendants[0].personality_sequence==1,"restored traits and stamp");
        auto next=source;next.event_id=101;next.sequence=2;
        check(d::apply(w,next,46,accepted).valid&&d::apply(*loaded,next,46,accepted).valid&&
              b::encode(w)==b::encode(*loaded),"same event after restore produces identical bytes");
        // Same actual birth transaction with different acquired parental
        // traits must produce the same inherited child personality.
        auto parent_a=std::make_unique<World>(w),parent_b=std::make_unique<World>(w);
        parent_b->descendants[0].personality.fill(95);
        const auto child_id=w.next_citizen_id;
        deliver(*parent_a,parent_a->descendants[0],parent_a->descendants[1]);
        deliver(*parent_b,parent_b->descendants[0],parent_b->descendants[1]);
        const auto natal=[&](const World& world){
            if(const auto* child=live_citizen(world,child_id))return child->birth_personality;
            for(std::size_t i=0;i<world.archive_count;++i)
                if(world.archive[i].citizen.id==child_id)return world.archive[i].citizen.birth_personality;
            throw std::runtime_error("birth identity missing");
        };
        check(natal(*parent_a)==natal(*parent_b),"acquired traits are not inherited as biology");
        auto invalid=source;invalid.pixel_id=1;invalid.sequence=1;
        check(!d::apply(w,invalid,73,accepted).valid,"founder never develops mortal traits");
        // Existing archive component uses the same versioned Citizen codec.
        auto dead=w.descendants[0];dead.health=0;dead.thirst=100;
        h::Segment segment{17,w.seed,0,{{dead,w.tick,DeathCause::dehydration}}};
        const auto archive=h::encode(segment);
        const auto decoded=h::decode(archive,17);
        check(h::encode(decoded)==archive&&decoded.records[0].citizen.birth_personality==dead.birth_personality&&
              decoded.records[0].citizen.personality_sequence==2,"archive traits retained");
        auto future=segment;future.records[0].citizen.personality_tick=w.tick+1;
        rejects([&]{(void)h::encode(future);},"trait change after death");
        rejects([&]{(void)h::decode(archive,18);},"foreign archive profile");
        auto old=bytes;old[4]=2;old[5]=0;
        const auto crc=storage::crc32(old,old.size()-4);
        for(unsigned i=0;i<4;++i)old[old.size()-4+i]=static_cast<std::uint8_t>(crc>>(8*i));
        rejects([&]{(void)b::decode(old,w.seed,w.tick);},"old schema rejected");
        std::cout<<"PASS personality birth, active state, exact replay and death archive codec\n";
        return 0;
    }catch(const std::exception& error){
        std::cerr<<"FAIL personality persistence: "<<error.what()<<'\n';return 1;
    }
}
