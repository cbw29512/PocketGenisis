#include "world_event_spectrum.hpp"
#include <set>
#include <string_view>
#include <array>
#include <iostream>
#include <stdexcept>

namespace s=genesis::event_spectrum;
static void check(bool ok,const char* what){if(!ok)throw std::runtime_error(what);}
int main(){
    try{
        std::set<std::string_view> names;
        for(unsigned f=1;f<=1000;++f){
            const auto name=s::title(f);
            check(!name.empty()&&names.insert(name).second,"every face has a unique nonempty name");
        }
        check(names.size()==1000&&s::title(0).empty()&&s::title(1001).empty(),"exact title coverage");
        check(s::title(594)=="Year of the Vorpal Bunny"&&s::title(595)=="Soothing North Winds"&&
              s::title(596)=="Bigfoot Discovered","owner example names preserved");
        std::array<unsigned,6> faces{};
        for(unsigned f=1;f<=1000;++f){
            const auto prior=f<=10?s::Band::catastrophic:f<=100?s::Band::adverse:
                f<=900?s::Band::neutral:f<=989?s::Band::favorable:s::Band::extraordinary;
            check(s::band(f)==prior,"exact annual face parity");
            ++faces[unsigned(s::band(f))];
        }
        check(faces==std::array<unsigned,6>{0,10,90,800,89,11},"exact inclusive band budget");
        check(s::band(0)==s::Band::invalid&&s::band(1001)==s::Band::invalid,"invalid displayed face");
        check(s::band(10)==s::Band::catastrophic&&s::band(11)==s::Band::adverse&&
              s::band(100)==s::Band::adverse&&s::band(101)==s::Band::neutral&&
              s::band(900)==s::Band::neutral&&s::band(901)==s::Band::favorable&&
              s::band(989)==s::Band::favorable&&s::band(990)==s::Band::extraordinary,
              "all band boundaries");
        std::array<unsigned,4> severity{};
        unsigned alien=0;
        for(unsigned f=1;f<=10;++f)for(unsigned c=1;c<=1000;++c){
            const auto p=s::classify(f,c);
            check(p.band==s::Band::catastrophic&&p.family!=s::Family::invalid,"valid disaster family");
            check(p.severity==(c<=10?s::Severity::world_shattering:
                  c<=100?s::Severity::severe:s::Severity::threat),"conditional severity parity");
            ++severity[unsigned(p.severity)];
        }
        for(unsigned c=1;c<=1000;++c){
            const auto family=s::classify(1000,c).family;
            check(family==(c<=10?s::Family::alien_artifact:s::Family::discovery),
                  "conditional extraordinary parity");
            alien+=family==s::Family::alien_artifact;
        }
        check(severity==std::array<unsigned,4>{0,9000,900,100},"conditional severity distribution");
        check(alien==10,"rare alien opportunity");
        check(s::classify(1).band==s::Band::invalid&&s::classify(1000,1001).band==s::Band::invalid&&
              s::classify(500,1).band==s::Band::invalid,"no missing or extra conditional roll");
        check(s::classify(1,1).family==s::Family::asteroid&&
              s::classify(4,1).family==s::Family::black_death&&
              s::classify(5,1).family==s::Family::influenza,"named disaster mappings");
        std::array<unsigned,6> observed{};
        unsigned shattering=0,artifacts=0;
        for(std::uint64_t seed=1;seed<=10;++seed)for(std::uint64_t year=1;year<=35040;++year){
            const auto p=s::schedule(seed,year);
            check(s::same(p,s::schedule(seed,year)),"deterministic proposal replay");
            const auto old=genesis::annual_world::schedule(seed,year);
            check(p.face==old.roll+1&&p.tick==old.tick&&p.year==year,"same raw annual selection and date");
            ++observed[unsigned(p.band)];
            shattering+=p.severity==s::Severity::world_shattering;
            artifacts+=p.family==s::Family::alien_artifact;
        }
        check(observed[0]==0,"no invalid annual proposal");
        std::cout<<"SPECTRUM sample_years=350400 catastrophe="<<observed[1]
                 <<" adverse="<<observed[2]<<" neutral="<<observed[3]
                 <<" favorable="<<observed[4]<<" extraordinary="<<observed[5]
                 <<" world_shattering="<<shattering<<" alien_artifacts="<<artifacts<<"\n";
        std::cout<<"PASS 1000 unique face titles, exact bands, conditional severity, deterministic annual proposal replay\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
