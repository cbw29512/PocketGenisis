#pragma once
#include "building_responsibility.hpp"

namespace genesis::infrastructure {
// Bounded first management pilot: actual local qualified founders maintain
// existing huts and teach mortal workers. A record identifies the last repairer, not an owner or
// a permanently appointed manager. No free maintenance or remote labor.
inline constexpr unsigned maintenance_threshold=90;
struct Upkeep {
    std::array<std::uint64_t,construction::site_count> last_worker{};
    Responsibilities roles{};
};
inline bool valid_upkeep(const World& w,const Upkeep& u,const Shelters& conditions) noexcept {
    for(unsigned k=0;k<u.last_worker.size();++k){
        const auto worker=u.last_worker[k];
        if(worker>=w.next_citizen_id||bool(worker)!=bool(conditions[k].last_repair))return false;
        if(worker>=3){
            const Citizen* person=live_citizen(w,worker);
            if(!person){
                for(std::size_t i=0;i<w.archive_count;++i)
                    if(w.archive[i].citizen.id==worker&&w.archive[i].death_tick>=conditions[k].last_repair){
                        person=&w.archive[i].citizen;break;
                    }
            }
            if(!person||!person->maintenance_learned||
               life_stage(*person,conditions[k].last_repair)<LifeStage::adult)return false;
        }
    }
    return true;
}
inline int maintenance_target(const World& w,const discovery::State& knowledge,
        const construction::State& sites,const Shelters& conditions,const Citizen& worker) noexcept {
    if(!qualified_repairer(w,knowledge,worker,construction::hut)||!discovery::available(worker))return -1;
    int best=-1,distance=9;
    for(unsigned k=0;k<conditions.size();++k){
        const auto& c=conditions[k];const auto& site=sites.sites[k];
        if(construction::kind_at(k)!=construction::hut||!matches(c,site)||
           !c.remaining||c.remaining>maintenance_threshold||site.tile>=w.tiles.size())continue;
        const auto& stock=w.tiles[site.tile];
        if(!stock.wood||!stock.stone)continue;
        const int d=std::abs(int(worker.x)-int(site.tile%width))+
                    std::abs(int(worker.y)-int(site.tile/width));
        if(d<distance){distance=d;best=int(k);}
    }
    return best;
}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
struct RepairOffer {
    unsigned slot{construction::site_count},pressure{};
};
inline RepairOffer maintenance_offer(const World& w,const discovery::State& knowledge,
        const construction::State& sites,const Shelters& conditions,const Citizen& worker) noexcept {
    if(w.tick==UINT64_MAX||!founder_policy::may_work(worker,w.tick)||
       discovery::inside_sanctuary(worker,w.movement_sanctuary)||
       discovery::is_researcher(knowledge,worker.id)||
       !work_accident::available()||!career::work_time::can_credit(worker.career_time,
        unsigned(career::registry::Role::shelter_maintainer),w.tick+1)||
       !land_walkable(w,worker.x,worker.y))return {};
    RepairOffer result{};int distance=9;
    unsigned missing=0;
    for(unsigned k=0;k<conditions.size();++k){
        const auto& condition=conditions[k];const auto& site=sites.sites[k];
        if(construction::kind_at(k)!=construction::hut||
           condition.remaining>maintenance_threshold||
           !repair_possible(w,knowledge,sites,k,worker,condition,w.tick+1,false)||
           !land_walkable(w,site.tile%width,site.tile/width))continue;
        const int d=std::abs(int(worker.x)-int(site.tile%width))+
                    std::abs(int(worker.y)-int(site.tile/width));
        if(d>=9)continue;
        if(d){
            if(worker.hunger>8||worker.thirst>8)continue;
            Citizen probe=worker;
            if(!move_toward(w,probe,site.tile%width,site.tile/width))continue;
        }
        missing=std::min(maximum_condition,missing+maximum_condition-condition.remaining);
        if(d<distance){distance=d;result.slot=k;}
    }
    result.pressure=career::shortage_bps(maximum_condition,maximum_condition-missing);
    return result;
}
#endif
// A mortal can spend its own discretionary action observing a genuine,
// same-tile repair performed earlier in this exact tick. No free lesson,
// invented historical event, inherited skill or remote teaching.
inline bool learn_maintenance(World& w,const construction::State& sites,
        const Shelters& conditions,const Upkeep& upkeep,Citizen& learner) noexcept {
    if(learner.id<3||learner.maintenance_learned||
       life_stage(learner,w.tick)<LifeStage::adult||!discovery::available(learner)||
       live_citizen(w,learner.id)!=&learner)return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(w.tick==UINT64_MAX)return false;
    const auto action_tick=w.tick+1;
#else
    const auto action_tick=w.tick;
#endif
    for(unsigned k=0;k<conditions.size();++k){
        if(!action_tick||conditions[k].last_repair!=action_tick||
           !matches(conditions[k],sites.sites[k])||
           construction::location(learner)!=sites.sites[k].tile)continue;
        const auto* teacher=live_citizen(w,upkeep.last_worker[k]);
        if(!teacher||teacher->id==learner.id||teacher->action!=Action::maintain||
           construction::location(*teacher)!=sites.sites[k].tile)continue;
        learner.maintenance_learned=1;learner.action=Action::learn_maintenance;
        return true;
    }
    return false;
}
// Executed during the existing discretionary action, after survival, care,
// rest and existing reserved work. Repair uses existing shared primitive.
// At a wear boundary the pre-aged state may refer to the upcoming tick;
// defer rather than repair against a future condition timestamp.
inline bool maintain(World& w,const discovery::State& knowledge,
        const construction::State& sites,Shelters& conditions,Upkeep& upkeep,Citizen& worker) noexcept {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // The survival phase acts before clock advance, just like wound care.
    // Retirees, founders and sanctuary residents cannot enter paid repair.
    if(w.tick==UINT64_MAX||!founder_policy::may_work(worker,w.tick)||
       discovery::inside_sanctuary(worker,w.movement_sanctuary))return false;
    const auto service_tick=w.tick+1;
    if(!career::work_time::can_credit(worker.career_time,
        unsigned(career::registry::Role::shelter_maintainer),service_tick))return false;
#endif
    if(learn_maintenance(w,sites,conditions,upkeep,worker))return true;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    const auto choice=maintenance_offer(w,knowledge,sites,conditions,worker);
    if(choice.slot>=construction::site_count)return false;
    const auto slot=choice.slot;
#else
    const auto k=maintenance_target(w,knowledge,sites,conditions,worker);
    if(k<0)return false;
    const auto slot=unsigned(k);
#endif
    const auto tile=sites.sites[slot].tile;
    if(construction::location(worker)!=tile){
        if(worker.hunger>8||worker.thirst>8)return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        return move_toward(w,worker,tile%width,tile/width);
#else
        move_toward(w,worker,tile%width,tile/width);return true;
#endif
    }
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(!career::registry::admit_paid_task(career::registry::Role::shelter_maintainer,
        worker,service_tick,[&]() noexcept {
            return repair(w,knowledge,sites,slot,worker,conditions[slot],service_tick);
        }))return false;
#else
    if(!repair(w,knowledge,sites,slot,worker,conditions[slot]))return false;
#endif
    upkeep.last_worker[slot]=worker.id;
#ifdef PG_D1000_RESEARCH_PROBE
    if(worker.id>=3) worker.maintenance_learned=1;
#endif
    worker.action=Action::maintain;
    accept_responsibility(w,knowledge,sites,conditions,upkeep.roles,slot,worker
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        ,service_tick
#endif
        );
    return true;
}
}
