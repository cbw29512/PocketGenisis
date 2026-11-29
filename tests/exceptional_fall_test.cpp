#include "../core/exceptional_fall.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
namespace e=exceptional;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
static std::uint64_t seed_for(e::Kind kind){
    for(std::uint64_t seed=0;seed<1000000;++seed)
        if(e::propose(seed,1).kind==kind)return seed;
    throw std::runtime_error("no fixture seed");
}
int main(){
    try{
        for(auto kind:{e::Kind::none,e::Kind::fragment,e::Kind::damaging_fall}){
            World w{};initialize(w,seed_for(kind));e::State state{};e::Event event{};
            const auto before=w.tiles;const auto rng=w.streams;
            w.tick=ticks_per_year-1;
            check(e::advance(w,state,event)&&event.kind==e::Kind::none,"no early draw");
            ++w.tick;
            check(e::advance(w,state,event)&&event.kind==kind,"annual draw");
            check(e::valid(state,w.tick),"conserved external material");
            std::uint64_t food=0,wood=0;
            for(std::size_t i=0;i<w.tiles.size();++i){
                food+=before[i].food-w.tiles[i].food;wood+=before[i].wood-w.tiles[i].wood;
                check(before[i].water==w.tiles[i].water&&before[i].stone==w.tiles[i].stone,"unaffected resources");
                const int d=std::abs(int(i%width)-int(event.tile%width))+
                            std::abs(int(i/width)-int(event.tile/width));
                if(kind!=e::Kind::damaging_fall||d>2)
                    check(before[i].food==w.tiles[i].food&&before[i].wood==w.tiles[i].wood,"local damage only");
            }
            check(food==event.food_lost&&wood==event.wood_lost,"loss accounting");
            check(state.delivered==event.delivered,"finite material delivery");
            for(unsigned i=0;i<rng.size();++i)check(w.streams[i].state==rng[i].state,"ordinary RNG untouched");
            auto count=state.events;
            check(e::advance(w,state,event)&&event.kind==e::Kind::none&&state.events==count,"no duplicate on same tick");
            w.tick=3*ticks_per_year;
            check(!e::advance(w,state,event),"skipped years rejected");
        }
        unsigned total=0,damaging=0;
        for(std::uint64_t seed=0;seed<1000000;++seed){
            auto event=e::propose(seed,1);
            total+=event.kind!=e::Kind::none;damaging+=event.kind==e::Kind::damaging_fall;
        }
        check(total>850&&total<1150&&damaging>20&&damaging<85,"seeded distribution sanity");
        std::cout<<"PASS annual opportunities, finite delivery, damage and replay; falls="<<total
                 <<" damaging="<<damaging<<'\n';return 0;
    }catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<'\n';return 1;}
}
