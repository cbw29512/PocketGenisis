#pragma once
#include "shelter_condition.hpp"
#include "population.hpp"

namespace genesis::housing {
// Residence is a claim to a physical bed, not ownership, management, or
// a statement that the resident is currently indoors. The current fixed
// hut catalog has no reuse; permanent building IDs are a later prerequisite.
inline constexpr unsigned beds_per_hut=construction::housing_capacity;
inline constexpr std::uint64_t absence_grace=ticks_per_year/12;
struct Resident {
    std::uint64_t id{},since{},last_near{};
};
struct State {
    std::array<std::array<Resident,beds_per_hut>,construction::site_count> beds{};
    std::uint64_t admitted{},departed{};
};
inline bool usable(const construction::State& sites,const infrastructure::Shelters& conditions,unsigned k) noexcept {
    return k<sites.sites.size()&&construction::kind_at(k)==construction::hut&&
        conditions[k].remaining&&infrastructure::matches(conditions[k],sites.sites[k]);
}
inline int home(const State& s,std::uint64_t id) noexcept {
    if(!id)return -1;
    for(unsigned k=0;k<s.beds.size();++k)
        for(const auto& b:s.beds[k])if(b.id==id)return int(k);
    return -1;
}
inline unsigned occupied(const State& s,unsigned k) noexcept {
    if(k>=s.beds.size())return 0;
    unsigned n=0;for(const auto& b:s.beds[k])n+=b.id!=0;return n;
}
inline bool valid(const World& w,const construction::State& sites,const infrastructure::Shelters& conditions,const State& s) noexcept {
    unsigned n=0;
    for(unsigned k=0;k<s.beds.size();++k){
        for(unsigned j=0;j<beds_per_hut;++j){
            const auto& b=s.beds[k][j];
            if(!b.id){if(b.since||b.last_near)return false;continue;}
            ++n;
            if(!usable(sites,conditions,k)||!live_citizen(w,b.id)||
               b.since<conditions[k].completion||!b.since||b.since>b.last_near||b.last_near>w.tick)return false;
            for(unsigned a=0;a<=k;++a)
                for(unsigned z=0;z<(a==k?j:beds_per_hut);++z)
                    if(s.beds[a][z].id==b.id)return false;
        }
    }
    return s.departed<=s.admitted&&s.admitted-s.departed==n;
}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
namespace residence_evidence {
inline constexpr unsigned version=1;
enum class Event : std::uint8_t { admitted,absence,unusable,death };
struct Receipt {
    std::uint64_t tick{},pixel{},since{};
    unsigned site{};
    Event event{};
};
inline void* context{};
inline void (*sink)(void*,const Receipt&) noexcept{};
inline void record(const World& w,const Resident& b,unsigned site,Event event) noexcept {
    if(sink)sink(context,{w.tick,b.id,b.since,site,event});
}
}
#endif
inline bool admit(const World& w,const construction::State& sites,const infrastructure::Shelters& conditions,
        State& s,unsigned k,const Citizen& c) noexcept {
    if(!w.tick||!c.health||live_citizen(w,c.id)!=&c||!usable(sites,conditions,k)||
       home(s,c.id)>=0||construction::location(c)!=sites.sites[k].tile||
       s.admitted==std::numeric_limits<std::uint64_t>::max())return false;
    // Dependent children do not independently claim a bed away from family.
    if(life_stage(c,w.tick)<LifeStage::adult&&
       home(s,c.parent1)!=int(k)&&home(s,c.parent2)!=int(k)&&home(s,c.guardian_id)!=int(k))return false;
    for(auto& b:s.beds[k])if(!b.id){
        b={c.id,w.tick,w.tick};++s.admitted;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        residence_evidence::record(w,b,k,residence_evidence::Event::admitted);
#endif
        return true;
    }
    return false;
}
inline void reconcile(const World& w,const construction::State& sites,const infrastructure::Shelters& conditions,State& s) noexcept {
    for(unsigned k=0;k<s.beds.size();++k){
        const auto tile=sites.sites[k].tile;
        for(auto& b:s.beds[k]){
            if(!b.id)continue;
            const auto* c=live_citizen(w,b.id);
            bool release=!c||!usable(sites,conditions,k);
            if(!release){
                const auto d=std::abs(int(c->x)-int(tile%width))+std::abs(int(c->y)-int(tile/width));
                if(d<=8)b.last_near=w.tick;
                release=d>8&&w.tick>=b.last_near&&w.tick-b.last_near>=absence_grace;
            }
            if(release){
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                using residence_evidence::Event;
                residence_evidence::record(w,b,k,!c?Event::death:
                    !usable(sites,conditions,k)?Event::unusable:Event::absence);
#endif
                b={};++s.departed;
            }
        }
    }
    bool vacancy=false;
    for(unsigned k=0;k<s.beds.size();++k)
        if(usable(sites,conditions,k)&&occupied(s,k)<beds_per_hut){vacancy=true;break;}
    if(!vacancy)return;
    // Fixed catalog scan; admit only people actually on a hut tile.
    // Adults first, then dependent family members. No forced movement.
    for(unsigned pass=0;pass<2;++pass){
        auto visit=[&](const Citizen& c){
            if((life_stage(c,w.tick)>=LifeStage::adult)!=(pass==0)||home(s,c.id)>=0)return;
            for(unsigned k=0;k<s.beds.size();++k)
                if(admit(w,sites,conditions,s,k,c))break;
        };
        for(const auto& c:w.founders)visit(c);
        for(std::size_t i=0;i<w.descendant_count;++i)visit(w.descendants[i]);
    }
}
inline unsigned unhoused(const World& w,const State& s) noexcept {
    unsigned n=0;
    for(unsigned k=0;k<s.beds.size();++k)n+=occupied(s,k);
    return unsigned(w.descendant_count+2)-n;
}
}
