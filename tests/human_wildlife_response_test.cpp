#include "../core/human_wildlife_response.hpp"
#include <iostream>
#include <stdexcept>
namespace w=genesis::wildlife;
namespace h=w::human_encounter;
namespace r=w::human_response;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        r::Context c{};
        c.encounter={h::Outcome::hunt_opportunity,w::deer};
        c.personality.fill(50);c.available.fill(true);
        c.living_mortal=true;c.animal_present=true;
        c.personality[5]=0;
        const auto cautious=r::assess(c);
        c.personality[5]=100;
        const auto daring=r::assess(c);
        check(cautious.distribution.valid&&daring.distribution.valid,"eligible encounter");
        check(cautious.distribution.count[r::retreat]>daring.distribution.count[r::retreat]&&
              cautious.distribution.count[r::hunt]<daring.distribution.count[r::hunt],"risk shifts preference");
        for(unsigned risk=0;risk<=100;++risk){
            c.personality[5]=static_cast<std::uint8_t>(risk);
            const auto a=r::assess(c);
            std::array<unsigned,r::count> counts{};
            for(unsigned roll=0;roll<100;++roll){
                const auto receipt=r::choose(c,roll);
                check(receipt.valid&&receipt.rolled&&receipt.roll==roll&&receipt.choice<r::count,
                      "exact decision receipt");
                ++counts[receipt.choice];
            }
            check(counts==a.distribution.count&&counts[r::hunt]&&counts[r::retreat]&&
                  counts[r::observe]&&counts[r::investigate]&&!counts[r::tame],"all allowed faces conserved");
        }
        c.available[r::hunt]=false;
        check(!r::assess(c).distribution.count[r::hunt],"unavailable hunt");
        c.available.fill(true);
        c.encounter={h::Outcome::hunt_opportunity,w::bear};
        check(!r::assess(c).distribution.valid,"unsupported hunting proposal");
        c.encounter={h::Outcome::threat,w::rabbit};
        check(!r::assess(c).distribution.valid,"invalid threat");
        c.encounter={h::Outcome::taming_opportunity,w::wolf};
        check(r::assess(c).distribution.count[r::tame]>0&&!r::assess(c).distribution.count[r::hunt],
              "taming opportunity not hunt");
        c.immediate_danger=true;
        const auto escape=r::choose(c,r::no_roll);
        check(escape.valid&&!escape.rolled&&escape.choice==r::retreat,"danger preempts choice");
        check(!r::choose(c,0).valid,"mandatory response uses no die");
        c.available[r::retreat]=false;
        check(!r::choose(c,r::no_roll).valid,"no available safe response");
        c.available.fill(true);c.immediate_danger=false;c.animal_present=false;
        c.encounter={h::Outcome::tracks,w::wolf};
        const auto tracks=r::assess(c);
        check(tracks.distribution.count[r::investigate]>0&&!tracks.distribution.count[r::observe]&&
              !tracks.distribution.count[r::hunt]&&!tracks.distribution.count[r::tame],"tracks not live target");
        c.protected_target=true;
        check(!r::assess(c).distribution.valid,"protected scope");
        c.protected_target=false;c.living_mortal=false;
        check(!r::assess(c).distribution.valid,"nonmortal admission");
        c.living_mortal=true;c.personality[0]=101;
        check(!r::assess(c).distribution.valid,"invalid trait");
        std::cout<<"PASS wildlife personality response, exact dice, safety and action eligibility\n";
        return 0;
    }catch(const std::exception& error){
        std::cerr<<"FAIL wildlife response: "<<error.what()<<'\n';return 1;
    }
}
