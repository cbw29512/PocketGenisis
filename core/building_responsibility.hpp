#pragma once
#include "shelter_condition.hpp"
#include "career_role_registry.hpp"
#ifdef PG_LAB_CAREER_EVIDENCE
#include "career_position_evidence.hpp"
#endif

namespace genesis::infrastructure {
// Responsibility is not ownership or a full-time labor reservation.
// A successful local repair may establish responsibility for one hut.
// Separate last repairer provenance lives in Upkeep.
struct Responsibility {
    std::uint64_t manager{},since{},last_near{},assignments{},vacancies{};
};
using Responsibilities=std::array<Responsibility,construction::site_count>;
// Shared standing-duty query; neither occupation nor last repair alone
// establishes a current responsibility.
inline bool has_responsibility(const Responsibilities& roles,std::uint64_t pixel) noexcept {
    if(!pixel)return false;
    for(const auto& role:roles)if(role.manager==pixel)return true;
    return false;
}
inline bool manager_eligible(const World& w,const discovery::State& knowledge,
        const construction::State& sites,const Shelters& conditions,unsigned k,
        std::uint64_t id) noexcept {
    if(k>=sites.sites.size()||construction::kind_at(k)!=construction::hut||
       !conditions[k].remaining||!matches(conditions[k],sites.sites[k]))return false;
    const auto* worker=live_citizen(w,id);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // An active soldier cannot also be the currently qualified civilian
    // caretaker. Same-tick demobilization does not grant a second work slot.
    if(worker&&!civilian_work_available(*worker,w.tick))return false;
#endif
    return worker&&worker->health&&qualified_repairer(w,knowledge,*worker,k);
}
inline bool valid_responsibilities(const World& w,const discovery::State& knowledge,
        const construction::State& sites,const Shelters& conditions,
        const Responsibilities& roles) noexcept {
    for(unsigned k=0;k<roles.size();++k){
        const auto& role=roles[k];
        if(role.vacancies>role.assignments||role.assignments-role.vacancies!=unsigned(role.manager!=0)||
           bool(role.manager)!=bool(role.since)||bool(role.manager)!=bool(role.last_near)||
           role.since>role.last_near||role.last_near>w.tick)return false;
        if(!conditions[k].completion&&(role.manager||role.assignments))return false;
        if(role.manager){
            if(role.since<conditions[k].completion||
               !manager_eligible(w,knowledge,sites,conditions,k,role.manager))return false;
            for(unsigned j=0;j<k;++j)if(roles[j].manager==role.manager)return false;
        }
    }
    return true;
}
// Death, loss of qualification, ruin or sustained departure releases the
// position. Temporary illness/urgent survival does not erase responsibility.
inline void reconcile_roles(
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        World& w,
#else
        const World& w,
#endif
        const discovery::State& knowledge,
        const construction::State& sites,const Shelters& conditions,
        Responsibilities& roles) noexcept {
    constexpr std::uint64_t absence_grace=ticks_per_year/12;
    for(unsigned k=0;k<roles.size();++k){
        auto& role=roles[k];if(!role.manager)continue;
        bool release=!manager_eligible(w,knowledge,sites,conditions,k,role.manager);
        if(!release){
            const auto* c=live_citizen(w,role.manager);
            const auto tile=sites.sites[k].tile;
            const auto d=std::abs(int(c->x)-int(tile%width))+std::abs(int(c->y)-int(tile/width));
            if(d<=8)role.last_near=w.tick;
            release=d>8&&w.tick>=role.last_near&&w.tick-role.last_near>=absence_grace;
        }
        if(release){
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            // Shelter responsibility may be supplemental. Only actual ruin
            // of a primary maintenance workplace displaces the occupation.
            const auto slot=live_slot(w,role.manager);
            if(slot>=2&&slot<live_capacity&&w.descendants[slot-2].health&&
               !conditions[k].remaining){
                auto& book=w.descendants[slot-2].career_time;
                const auto id=unsigned(career::registry::Role::shelter_maintainer);
                if(book.occupation==id)
                    (void)career::work_time::displace_on_closure(book,id,
                        career::opportunity({true,false,false,false,false,true}));
            }
#endif
#ifdef PG_LAB_CAREER_EVIDENCE
            // Classify only when a position actually releases. No additional
            // population scans during ordinary retained employment.
            using E=career::position::Event;
            auto reason=E::qualification_lost;
            const auto* worker=live_citizen(w,role.manager);
            if(!worker||!worker->health){
                reason=E::worker_missing;
                for(std::size_t i=0;i<w.archive_count;++i)
                    if(w.archive[i].citizen.id==role.manager){reason=E::death;break;}
            }else if(!conditions[k].remaining)reason=E::ruin;
            else if(manager_eligible(w,knowledge,sites,conditions,k,role.manager))
                reason=E::absence;
            career::position::record({w.tick,role.manager,sites.sites[k].started,
                role.since,role.assignments,role.vacancies+1,k,
                unsigned(career::registry::Role::shelter_maintainer),reason});
#endif
            role.manager=0;role.since=0;role.last_near=0;++role.vacancies;
        }
    }
}
// Only called after actual successful repair. A helper does not displace
// an existing manager; a vacant role may be filled by an unassigned worker.
inline bool accept_responsibility(const World& w,const discovery::State& knowledge,
        const construction::State& sites,const Shelters& conditions,
        Responsibilities& roles,unsigned k,const Citizen& worker
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        ,std::uint64_t service_tick=0
#endif
        ) noexcept {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(service_tick&&(w.tick==UINT64_MAX||service_tick!=w.tick+1))return false;
    const auto tick=service_tick?service_tick:w.tick;
#else
    const auto tick=w.tick;
#endif
    if(k>=roles.size()||!tick||roles[k].manager||
       roles[k].assignments==std::numeric_limits<std::uint64_t>::max()||
       conditions[k].last_repair!=tick||worker.action!=Action::maintain||
       live_citizen(w,worker.id)!=&worker||
       construction::location(worker)!=sites.sites[k].tile||
       !manager_eligible(w,knowledge,sites,conditions,k,worker.id))return false;
    for(const auto& role:roles)if(role.manager==worker.id)return false;
    auto& role=roles[k];
    const auto assign=[&]() noexcept {
        role.manager=worker.id;role.since=tick;role.last_near=tick;++role.assignments;
#ifdef PG_LAB_CAREER_EVIDENCE
        career::position::record({tick,worker.id,sites.sites[k].started,
            role.since,role.assignments,role.vacancies,k,
            unsigned(career::registry::Role::shelter_maintainer),career::position::Event::appointed});
#endif
        return true;
    };
    // Legacy founder service retains its existing semantics. All actual
    // mortal shelter appointments now use the shared employment boundary.
    // No extra persisted state or RNG: the same manager record owns the role.
    if(worker.id<3)return assign();
    const auto deployed=career::opportunity({true,qualified_repairer(w,knowledge,worker,k),
        matches(conditions[k],sites.sites[k])&&conditions[k].remaining!=0,
        construction::location(worker)==sites.sites[k].tile,false,false});
    return career::registry::admit_shelter_maintainer(worker,tick,assign,deployed);
}
}
