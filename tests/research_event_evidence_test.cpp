#define PG_D1000_RESEARCH_PROBE
#define PG_LAB_TECHNOLOGY_EVIDENCE
#include "../core/discovery.hpp"
#include <array>
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace d=genesis::discovery;
struct Receipts {
    std::array<d::ResearchReceipt,8> rows{};
    unsigned count{};
    bool overflow{};
};
static void collect(void* context,const d::ResearchReceipt& row) noexcept {
    auto& r=*static_cast<Receipts*>(context);
    if(r.count==r.rows.size()){r.overflow=true;return;}
    r.rows[r.count++]=row;
}
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto world=std::make_unique<World>();
        auto state=std::make_unique<d::State>();
        auto& w=*world;auto& s=*state;
        initialize(w,71);w.tick=20*ticks_per_year;
        for(unsigned i=0;i<2;++i){
            Citizen c{};c.id=3+i;c.health=100;c.birth_tick=1;c.lifespan_years=70;
            c.action=Action::idle;c.x=static_cast<std::uint16_t>(i);
            c.personality[0]=c.personality[3]=50;
            w.descendants[i]=c;
            w.tiles[i].wood=d::rules[d::fire].wood;
            w.tiles[i].stone=d::rules[d::fire].stone;
            w.tiles[i].food=0;
        }
        w.descendant_count=2;w.next_citizen_id=5;
        Receipts receipts{};
        d::research_context=&receipts;d::research_sink=collect;
        check(d::advance(w,s,d::probe_cadence).kind==d::EventKind::started,
              "fixture failed to start");
        check(s.experiment_count==2&&receipts.count==2,"one concurrent start disappeared");
        for(unsigned i=0;i<2;++i)
            check(receipts.rows[i].kind==d::EventKind::started&&!receipts.rows[i].drawn&&
                  receipts.rows[i].community!=0,"start incorrectly reported a probability draw");
        check(receipts.rows[0].community!=receipts.rows[1].community,"independent communities collapsed");
        for(unsigned i=0;i<d::work_required;++i){++w.tick;d::advance(w,s,d::probe_cadence);}
        check(!receipts.overflow&&receipts.count==4&&s.experiment_count==0,
              "one concurrent completion disappeared");
        unsigned successes=0;
        for(unsigned i=2;i<4;++i){
            const auto& r=receipts.rows[i];
            check(r.drawn&&r.admitted&&r.roll<probability::faces&&r.contributors==1&&
                  r.winning_faces==probability::annual_research_threshold(
                    {r.baseline_bp,r.complexity_bp,r.contributors,true,true}),
                  "receipt does not represent the actual admitted d1000 draw");
            const bool success=r.roll<r.winning_faces;
            check(success==(r.kind!=d::EventKind::failed)&&
                  r.level_after==r.level_before+unsigned(success),"outcome disagrees with roll");
            successes+=success;
        }
        check(s.successes==successes&&s.failures==2-successes,"receipt totals disagree with state");
        check(s.founder_archive==d::first_discovery_archive(s),
              "Founder archive differs from successful first-discovery records");
        d::research_sink=nullptr;d::research_context=nullptr;
        std::cout<<"PASS every concurrent research event and actual roll preserved\n";
        return 0;
    }catch(const std::exception& e){
        d::research_sink=nullptr;d::research_context=nullptr;
        std::cerr<<"FAIL research evidence: "<<e.what()<<'\n';return 1;
    }
}
