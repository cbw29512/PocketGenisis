#define PG_ANNUAL_WORLD_EVENT_PROBE
#include "../storage/annual_event_component.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace codec=storage::annual_event_component;
namespace a=annual_world;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
template<class F> static void rejects(F f,const char* why){
    try{f();}catch(const std::exception&){return;}
    throw std::runtime_error(why);
}
static void checksum(storage::Bytes& bytes){
    const auto end=bytes.size()-4;
    const auto crc=storage::crc32(bytes,end);
    for(unsigned i=0;i<4;++i)bytes[end+i]=static_cast<std::uint8_t>(crc>>(8*i));
}
int main(){
    try{
        auto w=std::make_unique<World>();
        auto twin=std::make_unique<World>();
        auto s=std::make_unique<exceptional::State>();
        auto loaded=std::make_unique<exceptional::State>();
        std::uint64_t seed=0;
        while(seed<1000000){
            const auto e=a::schedule(seed,1);
            if(e.kind==a::Kind::damaging_fall&&e.tick>1)break;
            ++seed;
        }
        check(seed<1000000,"find deterministic damaging event");
        initialize(*w,seed);
        const auto initial=codec::encode(*s,seed,0);
        codec::decode(initial,seed,0,*loaded);
        check(codec::encode(*loaded,seed,0)==initial,"empty component roundtrip");
        const auto e=a::schedule(seed,1);
        exceptional::Event event{},other{};
        for(w->tick=1;w->tick<e.tick;++w->tick)
            check(exceptional::advance(*w,*s,event),"pre-event ticks");
        --w->tick;
        const auto bytes=codec::encode(*s,seed,w->tick);
        codec::decode(bytes,seed,w->tick,*loaded);
        check(codec::encode(*loaded,seed,w->tick)==bytes,"pending event byte roundtrip");
        *twin=*w;
        // A legal date from the same year is still wrong for this seed.
        auto altered=*s;altered.scheduled.tick=e.tick==ticks_per_year?e.tick-1:e.tick+1;
        check(a::valid(altered.scheduled)&&!a::matches_seed(altered.scheduled,seed,w->tick),
              "structurally valid but wrong schedule rejected");
        rejects([&]{(void)codec::encode(altered,seed,w->tick);},"wrong schedule encode rejected");
        rejects([&]{codec::decode(bytes,seed+1,w->tick,*loaded);},"foreign seed rejected");
        rejects([&]{codec::decode(bytes,seed,w->tick+1,*loaded);},"foreign tick rejected");
        auto corrupt=bytes;corrupt.back()^=1;
        rejects([&]{codec::decode(corrupt,seed,w->tick,*loaded);},"CRC rejected");
        corrupt=bytes;corrupt[4]=99;checksum(corrupt);
        rejects([&]{codec::decode(corrupt,seed,w->tick,*loaded);},"unknown format rejected");
        corrupt=bytes;corrupt[24+40+8]^=1;checksum(corrupt);
        rejects([&]{codec::decode(corrupt,seed,w->tick,*loaded);},"mutated schedule rejected despite CRC");
        check(codec::encode(*loaded,seed,w->tick)==bytes,"failed decode leaves destination intact");
        ++w->tick;++twin->tick;
        check(exceptional::advance(*w,*s,event)&&exceptional::advance(*twin,*loaded,other),
              "resume through actual meteor");
        check(event.kind==exceptional::Kind::damaging_fall&&
              event.food_lost==other.food_lost&&event.wood_lost==other.wood_lost&&
              event.delivered==other.delivered,"same physical effects");
        for(std::size_t i=0;i<w->tiles.size();++i)
            check(w->tiles[i].food==twin->tiles[i].food&&w->tiles[i].wood==twin->tiles[i].wood,
                  "same resource transactions");
        const auto after=codec::encode(*s,seed,w->tick);
        check(codec::encode(*loaded,seed,twin->tick)==after,"identical post-event component bytes");
        check(exceptional::advance(*twin,*loaded,other)&&other.kind==exceptional::Kind::none,
              "already evaluated event not repeated");
        check(codec::encode(*loaded,seed,twin->tick)==after,"no duplicate delivery");
        std::cout<<"PASS seed-bound annual event component roundtrip and replay\n";return 0;
    }catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<'\n';return 1;}
}
