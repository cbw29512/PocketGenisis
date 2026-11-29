#define PG_INHERITED_PERCEPTION_PROBE
#include "../core/ecology.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        for(auto& t:w->tiles)t={};
        check(capability::perception_radius(0)==6&&capability::perception_radius(50)==8&&
              capability::perception_radius(100)==10,"bounded neutral awareness");
        Citizen low{};low.id=3;low.x=50;low.y=30;low.perception=0;low.hunger=80;
        Citizen high=low;high.perception=100;
        auto& food=w->tiles[30*width+59];food.food=2;
        auto& water=w->tiles[39*width+50];water.water=2;
        check(!find_resource(*w,low,false).found&&!find_resource(*w,low,true).found,"low local awareness");
        check(find_resource(*w,high,false).found&&find_resource(*w,high,true).found,"high real source awareness");
        Citizen neutral=low;neutral.perception=50;
        check(!find_resource(*w,neutral,false).found&&!find_resource(*w,50,30,false).found,"neutral parity outside radius");
        w->tiles[30*width+58].food=1;
        const auto a=find_resource(*w,neutral,false),b=find_resource(*w,50,30,false);
        check(a.found&&b.found&&a.x==b.x&&a.y==b.y,"neutral nearest source parity");
        w->tiles[30*width+58].food=0;
        act_survival(*w,low);act_survival(*w,high);
        check(low.action==Action::idle&&high.action==Action::move&&high.x==51,"one actual movement not teleport");
        check(food.food==2&&water.water==2&&low.hunger==81&&high.hunger==81,"no free resources");
        auto& p=w->founders[0];auto& q=w->founders[1];
        check(p.perception==capability::founding_score(42,1,capability::perception_domain),"founding score");
        p.perception=80;q.perception=60;w->tick=100;
        deliver(*w,p,q);
        const auto& child=w->descendant_count?w->descendants[0]:w->archive[0].citizen;
        check(child.perception==capability::inherited_score(42,3,80,60,capability::perception_domain)&&
              child.perception>=60&&child.perception<=80,"actual inheritance");
        check(capability::individual(42,3,capability::perception_domain).state!=
              capability::individual(42,3,capability::endurance_domain).state,"independent seed domains");
        low.perception=101;check(!valid_agent(low),"reject invalid score");
        std::cout<<"PASS perception awareness, movement, actual stock and inheritance\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
