#define PG_UTILITY_AI_PROBE
#define PG_INFANT_CARE_PROBE
#define PG_FATIGUE_PROBE
#include "survival.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace u=genesis::utility_ai;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        w->tick=3*ticks_per_year;
        auto& parent=w->founders[0];parent.personality={90,80,80,70,65,60};
        parent.x=5;parent.y=6;parent.hunger=parent.thirst=parent.fatigue=0;
        const auto traits_before=parent.personality;
        const auto free=u::evaluate(parent,{});
        check(free.value[u::wonder]==90&&free.value[u::care]==0,"personal baseline");
        w->descendant_count=1;w->next_citizen_id=4;
        auto& child=w->descendants[0];child.id=3;child.parent1=1;child.parent2=2;
        child.x=5;child.y=6;child.birth_tick=w->tick-1;child.hunger=70;
        auto contexts=u::local_contexts(*w);
        check(contexts[0].dependents==1&&contexts[0].dependent_need==70,"actual local dependent");
        const auto busy=u::evaluate(parent,contexts[0]);
        check(busy.value[u::care]>0&&busy.value[u::wonder]<free.value[u::wonder]&&
              busy.value[u::invention]<free.value[u::invention]&&
              busy.value[u::exploration]<free.value[u::exploration],"care displaces discretionary drives");
        child.x=20;check(u::local_contexts(*w)[0].dependents==0,"no remote observation");
        child.x=5;child.birth_tick=w->tick-2*ticks_per_year;
        auto independent=u::evaluate(parent,u::local_contexts(*w)[0]);
        check(independent.value==free.value&&parent.personality==traits_before,"independence restores baseline without trait mutation");
        parent.thirst=80;
        auto stressed=u::evaluate(parent,{});
        check(stressed.value[u::survival]==80&&stressed.value[u::wonder]<free.value[u::wonder],"stress remains after independence");
        parent.thirst=0;
        const auto allowed=u::Mask(u::bit(u::idle)|u::bit(u::wander));
        const auto weights=u::weights(busy,allowed);
        check(weights.value[u::feed]==0&&weights.value[u::experiment]==0,"unavailable actions excluded");
        Rng a{123},b{123};u::Choice x{},y{};
        unsigned parent_wanders=0,free_wanders=0;
        const auto free_weights=u::weights(free,allowed);
        for(unsigned i=0;i<1000;++i){
            check(u::select(weights,a,x)&&u::select(weights,b,y)&&x==y,"seeded choice replay");
            check(x==u::idle||x==u::wander,"eligible result only");
            parent_wanders+=x==u::wander;
        }
        Rng compare{123};
        for(unsigned i=0;i<1000;++i){
            check(u::select(free_weights,compare,x),"free choice");
            free_wanders+=x==u::wander;
        }
        check(parent_wanders<free_wanders,"care reduces actual sampled exploration");
        const auto before=a.state;
        check(!u::select({},a,x)&&a.state==before,"zero weight no draw");
        // Independent previous implementation: preserve choices AND exact RNG
        // consumption even for sparse, single-option and empty allocations.
        Rng new_rng{987},old_rng{987},cases{1234};
        for(unsigned i=0;i<10000;++i){
            u::Weights sample{};
            for(auto& value:sample.value){
                std::uint32_t n{};cases.bounded(256,n);
                value=std::uint8_t(n);
            }
            if(i%3==0)sample.value.fill(0);
            if(i%3==1)sample.value[u::wander]=0;
            if(i%5==0){sample.value.fill(0);sample.value[u::idle]=7;}
            unsigned total=0;for(auto value:sample.value)total+=value;
            std::uint32_t ticket{};
            auto expected=u::idle;
            const bool drawn=old_rng.bounded(total,ticket);
            if(drawn)for(unsigned k=0;k<u::choice_count;++k){
                if(ticket<sample.value[k]){expected=static_cast<u::Choice>(k);break;}
                ticket-=sample.value[k];
            }
            u::Choice actual{};
            check(u::select(sample,new_rng,actual)==drawn&&actual==expected&&
                  new_rng.state==old_rng.state,"weighted action and RNG parity");
        }
        // Runtime seam: every step still uses authoritative movement/needs.
        const auto clone=std::make_unique<World>(*w);
        for(unsigned i=0;i<100;++i)
            check(step_survival(*w)&&step_survival(*clone),"opt-in survival tick");
        check(w->tick==clone->tick&&w->streams[decisions].state==clone->streams[decisions].state&&
              w->founders[0].x==clone->founders[0].x&&w->founders[0].y==clone->founders[0].y,"actual runtime replay");
        check(parent.personality==traits_before,"runtime personality stable");
        std::cout<<"UTILITY_AI care_wanders="<<parent_wanders<<" independent_wanders="<<free_wanders<<" /1000\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
