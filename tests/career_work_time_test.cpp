#define PG_LAB_CAREER_TIME_EXPERIMENT
#include "../tools/lab_full_profile.hpp"
#include "../core/integrated_profile.hpp"
#include "../core/cooking.hpp"
#include "../storage/lab_world_component.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        auto knowledge=std::make_unique<discovery::State>();
        w->tick=20*ticks_per_year;w->descendant_count=1;w->next_citizen_id=4;
        auto& c=w->descendants[0];c.id=3;c.birth_tick=1;c.parent1=1;c.parent2=2;
        c.x=10;c.y=10;c.personality.fill(50);
        construction::State sites{};storage::State reserve{};
        const auto tile=construction::location(c);
        sites.sites[construction::store].stage=construction::Stage::complete;
        sites.sites[construction::store].tile=tile;
        w->tiles[tile].food=50;
        auto* holder=discovery::insert_holder(*knowledge,c.id);
        check(holder!=nullptr,"holder");holder->community=0;
        knowledge->community_count=1;knowledge->communities[0].id=7;
        auto& tech=knowledge->communities[0].annual[discovery::food_storage];
        reserve.target=10;reserve.refilling=true;
        check(!storage::deposit(*w,sites,reserve,c,knowledge.get())&&!c.career_time.last_tick,"blocked work earns nothing");
        tech.level=1;
        check(storage::deposit(*w,sites,reserve,c,knowledge.get())&&c.career_time.ticks[3]==1&&
              c.career_time.last_tick==w->tick&&w->tiles[tile].food==49,"actual paid storage tick");
        check(!storage::deposit(*w,sites,reserve,c,knowledge.get())&&c.career_time.ticks[3]==1&&
              w->tiles[tile].food==49,"duplicate rejected before resource mutation");
        ++w->tick;
        check(storage::deposit(*w,sites,reserve,c,knowledge.get())&&c.career_time.ticks[3]==2&&
              valid_career_time(c,w->tick),"next real work tick");
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        auto career=c.career_time;
        for(auto state:{career::Opportunity::not_established,career::Opportunity::temporarily_blocked,
                        career::Opportunity::operational})
            check(!career::work_time::displace_on_closure(career,7,state)&&career.occupation==7&&
                  career.ticks[3]==2,"temporary technology loss preserves career and experience");
        check(!career::work_time::displace_on_replacement(career,7,
              {career::Opportunity::operational,2,1,1,true})&&career.occupation==7,
              "partial replacement preserves needed profession");
        check(career::work_time::displace_on_replacement(career,7,
              {career::Opportunity::operational,2,0,2,true})&&!career.occupation&&
              career.ticks[3]==2&&career::work_time::valid(career,c.id,c.birth_tick,0,ticks_per_year,w->tick),
              "confirmed closure preserves earned work");
        check(career::work_time::credit(career,4,w->tick+1)&&career.occupation==4&&
              career.occupation_since==w->tick+1&&career.ticks[3]==2,
              "actual new work establishes occupation");
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        auto independent=c.career_time;
        const auto retire_at=w->tick+1;
        check(career::work_time::retire(independent,7,retire_at,w->tick-1)&&
              !independent.occupation&&independent.retired_since==retire_at&&
              !career::work_time::can_credit(independent,7,retire_at+1)&&
              career::work_time::valid(independent,c.id,c.birth_tick,0,ticks_per_year,retire_at),
              "retirement preserves history and blocks paid labor");
        check(career::work_time::resume(independent)&&
              career::work_time::credit(independent,8,retire_at+1)&&
              independent.occupation==8&&independent.ticks[3]==2,
              "support loss permits actual paid occupational re-entry");
#endif
        auto b=c.career_time;
        b.ticks[0]=UINT64_MAX;
        check(!career::work_time::valid(b,c.id,c.birth_tick,0,ticks_per_year,w->tick),"impossible cumulative time");
        check(!career::work_time::valid(c.career_time,1,0,0,ticks_per_year,w->tick),"founder excluded");
        std::cout<<"PASS paid work time, no duplicate credit, and chronology\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
