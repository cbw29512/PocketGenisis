#include "../tools/lab_full_statistics.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace genesis;
namespace a=annual_world;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        std::array<unsigned,a::catalog.size()> selected{};
        std::array<unsigned,5> effective{};
        unsigned enabled_faces=0,disabled_faces=0;
        for(unsigned roll=0;roll<a::faces;++roll){
            const auto& raw=a::selected(roll);
            const auto& resolved=a::effective(roll);
            const auto index=static_cast<unsigned>(&raw-a::catalog.data());
            check(index<selected.size(),"selected catalog index");
            ++selected[index];
            ++effective[static_cast<unsigned>(resolved.category)];
            if(raw.enabled){
                enabled_faces+=1;
                check(&resolved==&raw,"enabled event preserves its effect");
            }else{
                disabled_faces+=1;
                check(&resolved==&a::catalog[0],"disabled event resolves to ordinary year");
            }
        }
        for(unsigned i=0;i<a::catalog.size();++i)
            check(selected[i]==a::catalog[i].faces,"every declared face is represented exactly");
        check(a::total_faces()==1000,"exactly 1000 event faces");
        check(effective[0]==750&&effective[1]==67&&effective[2]==72&&
              effective[3]==110&&effective[4]==1,"effective category distribution");
        check(enabled_faces==854&&disabled_faces==146,"enabled and reserved face budgets");
        check(effective[0]+effective[1]+effective[2]+effective[3]+effective[4]==1000,
              "effective probabilities conserve all faces");
        std::ostringstream report;
        lab::full_engine::write_event_catalog(report);
        const auto csv=report.str();
        for(const char* token:{"effective_category,normal,750,750000",
                               "effective_category,favorable,67,67000",
                               "effective_category,unfavorable,72,72000",
                               "effective_category,neutral,110,110000",
                               "effective_category,exceptional,1,1000",
                               "event,extended_autumn,10,10000,favorable,0,normal,normal"})
            check(csv.find(token)!=std::string::npos,"catalog report contains exact selected/effective probability");
        for(std::uint64_t seed=0;seed<100;++seed)
            for(std::uint64_t year=1;year<=20;++year){
                const auto event=a::schedule(seed,year);
                check(a::valid(event)&&a::matches_seed(event,seed,event.tick),
                      "one deterministic event identity per world-year");
                check(event.tick>(year-1)*ticks_per_year&&event.tick<=year*ticks_per_year,
                      "event scheduled inside its world year");
            }
        std::cout<<"PASS 62-event catalog; effective faces normal=750 favorable=67 adverse=72 neutral=110 exceptional=1; reserved=146\n";
        return 0;
    }catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<'\n';return 1;}
}
