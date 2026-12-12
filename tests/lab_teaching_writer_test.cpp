// Exercise the actual research teaching owner and dual CSV writer without a long run.
#define PG_D1000_RESEARCH_PROBE
#define PG_LAB_TECHNOLOGY_EVIDENCE
#include "../tools/lab_research_evidence.hpp"
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace d=genesis::discovery;
struct Names {
    std::string display(std::uint64_t id) const {return "Pixel #"+std::to_string(id);}
};
int main(int argc,char** argv) {
    if(argc!=2)return 1;
    try {
        auto world=std::make_unique<World>();
        auto state=std::make_unique<d::State>();
        auto& w=*world;auto& s=*state;
        initialize(w,42);
        w.tick=30*ticks_per_year;
        for(unsigned i=0;i<2;++i){
            auto& c=w.descendants[i];
            c.id=3+i;c.health=100;c.birth_tick=1;c.lifespan_years=70;
            c.action=Action::idle;c.x=2;c.y=2;
            c.parent1=1;c.parent2=2;
        }
        w.descendant_count=2;w.next_citizen_id=5;
        auto* teacher=d::insert_holder(s,3);
        if(!teacher||!d::ensure_community(w,s,*teacher,w.descendants[0]))return 2;
        teacher=&s.holders[d::holder_index(s,3)];
        teacher->known=d::tech_bit(d::fire);
        auto* unit=d::reserve_annual(s,teacher->community,d::fire);
        if(!unit)return 3;
        unit->level=unit->historical_max=1;
        const std::string prefix=argv[1];
        std::ofstream events(prefix+".events.csv");
        events.exceptions(std::ios::failbit|std::ios::badbit);
        events<<"tick,event_kind,technology,pixel_id,name_v1,technology_name\n";
        lab::ResearchEvidence writer(prefix);
        const auto result=d::teach(w,s);
        if(result.kind!=d::EventKind::taught||result.founder!=4||s.teachings!=1||
           !d::holder_at(s,4)||(d::holder_at(s,4)->known&d::tech_bit(d::fire))==0)return 4;
        writer.drain(events,Names{});writer.flush();events.flush();
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 5;}
}
