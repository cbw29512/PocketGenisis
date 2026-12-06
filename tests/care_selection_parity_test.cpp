#define PG_INFANT_CARE_PROBE
#define PG_CARE_TRIAGE_PROBE
#include "../core/care.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;

// Independent pre-optimization selection for exact behavioral comparison.
static const Citizen* reference(const World& w,const Citizen& child,int radius,
                               const CareRequests* requests,bool protect) noexcept {
    auto eligible=[&](const Citizen& c) {
        return !founder_policy::protected_citizen(c,w.tick,protect)&&
               life_stage(c,w.tick)>=LifeStage::adult&&c.health>=50&&
               c.personality[2]>=50&&care_window(c,child,1)&&
               (!requests||!(*requests)[live_slot(w,c.id)]);
    };
    if(const auto* g=live_citizen(w,child.guardian_id))
        if(eligible(*g)&&distance_between(*g,child)<=radius)return g;
    const Citizen* best=nullptr;
    int best_distance=radius+1;
    auto consider=[&](const Citizen& c){
        if(!eligible(c))return;
        const auto distance=distance_between(c,child);
        if(distance>radius)return;
        if(!best||distance<best_distance||(distance==best_distance&&
           (c.personality[2]>best->personality[2]||
            (c.personality[2]==best->personality[2]&&c.id<best->id)))){
            best=&c;best_distance=distance;
        }
    };
    for(const auto& c:w.founders)consider(c);
    for(std::size_t i=0;i<w.descendant_count;++i)consider(w.descendants[i]);
    return best;
}
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        w->tick=40*ticks_per_year;
        const auto n=std::min<std::size_t>(descendant_capacity,120);
        w->descendant_count=n;
        w->next_citizen_id=n+3;
        CareRequests requests{};
        for(unsigned seed=0;seed<64;++seed){
            for(std::size_t i=0;i<n;++i){
                auto& c=w->descendants[i];c.id=i+3;
                c.parent1=1;c.parent2=2;c.birth_tick=i%5?w->tick-25*ticks_per_year:w->tick-1;
                c.x=(i*7+seed)%width;c.y=(i*3+seed)%height;
                c.health=(i+seed)%7?100:40;
                c.personality[2]=(i*11+seed)%101;
                c.hunger=(i+seed)%27;c.thirst=(i*5+seed)%27;
                c.guardian_id=(i+1)%n+3;
                requests[i+2]=(i+seed)%3?0:1;
            }
            // Dense and dispersed maps, including boundary coordinates.
            if(seed%2==0)for(std::size_t i=0;i<n;++i){
                w->descendants[i].x=i%4;w->descendants[i].y=i%3;
            }
            for(std::size_t i=0;i<n;i+=5){
                const auto& child=w->descendants[i];
                for(int radius:{0,1,4})for(bool protect:{false,true})
                    for(const CareRequests* r:{static_cast<const CareRequests*>(nullptr),
                                               static_cast<const CareRequests*>(&requests)})
                        if(local_orphan_carer(*w,child,radius,r,protect)!=reference(*w,child,radius,r,protect))
                            throw std::runtime_error("care selection differs from reference");
            }
        }
        std::cout<<"PASS: exact care selection parity across sparse/dense maps\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
