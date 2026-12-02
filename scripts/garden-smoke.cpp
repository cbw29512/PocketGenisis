#include "../core/garden_tick.hpp"
#include <charconv>
#include <cstdio>
#include <cstring>

int main(int argc,char** argv) {
    using namespace genesis;
    std::uint64_t years=1,seed=42;
    auto parse=[](const char* arg,std::uint64_t& value) {
        const auto end=arg+std::strlen(arg);
        const auto result=std::from_chars(arg,end,value);
        return result.ec==std::errc{}&&result.ptr==end;
    };
    if(argc>3||(argc>1&&!parse(argv[1],years))||
       (argc>2&&!parse(argv[2],seed))||years==0||years>20) {
        std::fprintf(stderr,"Usage: garden-smoke [years 1..20] [seed]\n");
        return 2;
    }
    static World w{};
    founder_policy::Sanctuary s{0,0,3,3,founder_policy::Phase::founding};
    if(!garden::initialize_garden_world(w,seed,s))return 3;
    std::puts("seed,tick,living,deaths,pregnancies,phase");
    for(std::uint64_t i=0;i<years*ticks_per_year;++i) {
        Production p{};
        if(!garden::step(w,s,p,20)||!valid_population(w)) {
            std::fprintf(stderr,"Garden validation failed at tick %llu\n",
                         static_cast<unsigned long long>(w.tick));
            return 4;
        }
        for(const auto& f:w.founders)
            if(f.health!=100||f.hunger||f.thirst||is_ill(f)||
               !founder_policy::contains(s,f.x,f.y)) {
                std::fprintf(stderr,"Watcher invariant failed\n");return 5;
            }
        if(w.tick%ticks_per_year==0) {
            std::printf("%llu,%llu,%zu,%zu,%zu,%u\n",
                static_cast<unsigned long long>(seed),
                static_cast<unsigned long long>(w.tick),
                static_cast<std::size_t>(w.descendant_count),
                static_cast<std::size_t>(w.archive_count),
                static_cast<std::size_t>(w.pregnancy_count),
                static_cast<unsigned>(s.phase));
            std::fflush(stdout);
        }
    }
    return 0;
}
