#include "../core/garden_tick.hpp"
#include "../core/population_statistics.hpp"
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
    std::puts("seed,tick,living,deaths,pregnancies,phase,protected_children,mortal_adults,inside_garden,founder_pregnancies,mortal_pregnancies,issued,infants,children,adolescents,adults,elders,starvation,dehydration,old_age,childbirth,disease,parental_childbirth,oldest_living_ticks,longest_completed_ticks");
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
            std::size_t children=0,adults=0,inside=0,founder_pregnancies=0;
            for(std::size_t j=0;j<w.descendant_count;++j) {
                const auto& c=w.descendants[j];
                children+=founder_policy::protected_child(c,w.tick);
                adults+=life_stage(c,w.tick)>=LifeStage::adult;
                inside+=founder_policy::contains(s,c.x,c.y);
            }
            for(std::size_t j=0;j<w.pregnancy_count;++j)
                founder_pregnancies+=w.pregnancies[j].parent1==1;
            PopulationStatistics stats{};
            if(!population_statistics(w,stats)) {
                std::fprintf(stderr,"Population statistics reconciliation failed\n");
                return 6;
            }
            std::printf("%llu,%llu,%zu,%zu,%zu,%u,%zu,%zu,%zu,%zu,%zu",
                static_cast<unsigned long long>(seed),
                static_cast<unsigned long long>(w.tick),
                static_cast<std::size_t>(w.descendant_count),
                static_cast<std::size_t>(w.archive_count),
                static_cast<std::size_t>(w.pregnancy_count),
                static_cast<unsigned>(s.phase),children,adults,inside,
                founder_pregnancies,w.pregnancy_count-founder_pregnancies);
            std::printf(",%zu",stats.issued);
            for(auto count:stats.stages)std::printf(",%zu",count);
            for(auto count:stats.causes)std::printf(",%zu",count);
            std::printf(",%llu,%llu\n",
                static_cast<unsigned long long>(stats.oldest_living_ticks),
                static_cast<unsigned long long>(stats.longest_completed_ticks));
            std::fflush(stdout);
        }
    }
    return 0;
}
