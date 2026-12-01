#define PG_DISPOSABLE_SCALE_PROBE
#define PG_ADVANCED_GEOLOGY_LAB_PROBE
#include "mining_work.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>

using namespace genesis;
namespace m=mining;
namespace tr=terrain_resources;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,43);
        auto geology=std::make_unique<tr::State>();
        construction::State buildings{};
        m::Site site{};
        w->tick=30*ticks_per_year;w->descendant_count=1;w->next_citizen_id=4;
        auto& c=w->descendants[0];c=Citizen{};c.id=3;c.parent1=1;c.parent2=2;
        c.birth_tick=1;c.x=10;c.y=10;c.purpose=Purpose::gatherer;
        const auto tile=construction::location(c);
        auto& deposit=geology->deposits[tile];deposit={5,tr::Mineral::iron,0};
        auto& ground=w->tiles[tile];ground.wood=20;ground.stone=20;
        const auto step=[&](m::Access access=m::Access{true,true}){
            ++w->tick;return m::work(*w,*geology,buildings,site,c.id,access);
        };
        check(step({})==m::Result::denied&&!deposit.discovered,"no knowledge, no prospecting");
        check(step()==m::Result::survey_work&&!deposit.discovered,"survey consumes work");
        check(m::work(*w,*geology,buildings,site,c.id,{true,true})==m::Result::denied,
              "no same-tick double labor");
        m::Site second{};
        check(m::work(*w,*geology,buildings,second,c.id,{true,true})==m::Result::denied&&
              second.stage==m::Stage::empty&&second.labor==0,
              "same citizen cannot spend another action at a different site");
        // Another adult still has an independent action in the same tick.
        w->descendant_count=2;w->next_citizen_id=5;
        auto& other=w->descendants[1];other=c;other.id=4;other.x=11;
        other.last_industrial_tick=0;
        check(m::work(*w,*geology,buildings,second,other.id,{true,true})==m::Result::survey_work,
              "different citizen retains independent labor");
        ++c.x;
        check(step()==m::Result::denied,"no remote work");
        --c.x;
        c.hunger=12;
        check(step()==m::Result::denied,"urgent survival takes priority");
        c.hunger=0;
        check(step()==m::Result::survey_work,"second survey action");
        check(step()==m::Result::survey_complete&&deposit.discovered,"local survey reveals deposit");
        check(step({true,false})==m::Result::denied,"mining training required");
        ground.wood=0;
        check(step()==m::Result::denied&&ground.stone==20,"cannot build unpaid");
        ground.wood=20;
        check(step()==m::Result::started&&ground.wood==16&&ground.stone==17,"pay construction materials");
        for(unsigned i=1;i<m::build_ticks;++i)
            check(step()==m::Result::building&&deposit.remaining==5,"actual building labor");
        check(step()==m::Result::built&&site.stage==m::Stage::operating,"mine completed");
        check(step()==m::Result::tool_crafted&&ground.stone==16&&site.stock==0,"pay for tool");
        for(unsigned i=0;i<5;++i){
            check(step()==m::Result::extracted,"staffed extraction");
            check(site.stock+deposit.remaining==5,"deposit conservation");
        }
        check(site.stage==m::Stage::exhausted&&site.stock==5&&site.extracted==5,
              "finite deposit exhausted");
        check(step()==m::Result::denied&&site.stock==5,"no hidden regeneration");
        check(construction::tools::valid(site.tool)&&site.tool.remaining==3,"tool wear ledger");
        check(site.labor==m::survey_ticks+1+m::build_ticks+1+5,"actual labor accounting");
        check(site.last_worker==3,"worker provenance");
        m::Site oil{};
        deposit={20,tr::Mineral::petroleum,0};
        for(unsigned i=0;i<m::survey_ticks;++i){
            ++w->tick;m::work(*w,*geology,buildings,oil,c.id,{true,true});
        }
        ++w->tick;
        check(m::work(*w,*geology,buildings,oil,c.id,{true,true})==m::Result::denied,
              "primitive mining cannot drill petroleum");
        std::cout<<"PASS staffed mining: paid work, finite ore and tool wear\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
