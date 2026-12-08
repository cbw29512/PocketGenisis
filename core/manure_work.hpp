#pragma once
#include "livestock.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "population.hpp"
#endif
namespace genesis::manure {
inline constexpr unsigned amendment_threshold=40;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline constexpr unsigned cargo_lifecycle_version=1;
inline bool valid_carrier(const World& w,const Store& s) noexcept {
    return bool(s.carrier)==bool(s.mortal_carried)&&
        (!s.carrier||(s.carrier>=3&&live_citizen(w,s.carrier)&&
                      live_citizen(w,s.carrier)->health));
}
// Finalize after all mortality phases, while the authoritative death
// receipt is still resident. Unrecoverable carried waste is a real
// inventory loss, not production, fertilizer, or measured pollution.
inline bool reconcile_carrier(const World& w,Store& s) noexcept {
    if(!valid(s)||bool(s.carrier)!=bool(s.mortal_carried))return false;
    if(valid_carrier(w,s))return true;
    bool died=false;
    for(std::size_t i=w.archive_count;i>0;--i){
        const auto& d=w.archive[i-1];
        if(d.death_tick!=w.tick)break;
        if(d.citizen.id==s.carrier){died=true;break;}
    }
    if(!died||s.lost>UINT64_MAX-s.mortal_carried)return false;
    s.lost+=s.mortal_carried;s.mortal_carried=0;s.carrier=0;
    return valid(s);
}
#endif
inline bool qualified(const World& w,const discovery::State& knowledge,const Citizen& c) noexcept {
#ifdef PG_D1000_RESEARCH_PROBE
    return founder_policy::may_work(c,w.tick)&&discovery::available(c)&&
           discovery::actor_knows(knowledge,c,discovery::soil_amendment);
#else
    (void)w;
    return is_founder(c)&&discovery::available(c)&&
           (knowledge.known[c.id-1]&discovery::tech_bit(discovery::soil_amendment));
#endif
}
inline int target_field(const World& w,const construction::State& sites,
                        const multi_field::State& farms,const Citizen& c) noexcept {
    int selected=-1,best=width+height;
    for(unsigned i=0;i<construction::field_count;++i) {
        const auto& site=sites.sites[construction::field_slot(i)];
        const auto& crop=farms.crops[i];
        if(site.stage!=construction::Stage::complete||site.tile>=w.tiles.size()||
           crop.stage||crop.nutrients.fertility>=amendment_threshold||
           w.tiles[site.tile].water<12) continue;
        const int d=std::abs(int(c.x)-int(site.tile%width))+std::abs(int(c.y)-int(site.tile/width));
        if(d<best) {best=d;selected=static_cast<int>(i);}
    }
    return selected;
}
// Selection is read-only except for ordinary movement. Reserve one
// local transaction for the authoritative post-survival labor phase.
enum class Task : std::uint8_t {none,collect,apply};
inline bool seek(const World& w,const discovery::State& knowledge,
                 const construction::State& sites,const multi_field::State& farms,
                 const Store& s,Citizen& c,Task& task) noexcept {
    if(!qualified(w,knowledge,c)) return false;
    const auto field=target_field(w,sites,farms,c);
    if(field<0) return false;
    std::size_t destination{};
    Task intended{};
#ifdef PG_D1000_RESEARCH_PROBE
    const auto held=c.id>=3?(s.carrier==c.id?s.mortal_carried:std::uint8_t{0}):
        (c.id>=1&&c.id<=2?s.carried[unsigned(c.id-1)]:std::uint8_t{0});
#else
    const auto held=s.carried[unsigned(c.id-1)];
#endif
    if(held) {
        destination=sites.sites[construction::field_slot(unsigned(field))].tile;
        intended=Task::apply;
    } else {
        if(!s.balance||!livestock::ready_pen(w,sites)) return false;
        destination=sites.sites[construction::enclosure].tile;intended=Task::collect;
    }
    if(construction::location(c)==destination) {task=intended;return true;}
    if(c.hunger>8||c.thirst>8) return false;
    move_toward(w,c,destination%width,destination/width);return true;
}
inline bool work(const World& w,const discovery::State& knowledge,
                 const construction::State& sites,multi_field::State& farms,
                 Store& s,const Citizen& c,Task task) noexcept {
    if(!qualified(w,knowledge,c)) return false;
    const auto field=target_field(w,sites,farms,c);
    if(field<0) return false;
    if(task==Task::collect) {
        if(!livestock::ready_pen(w,sites)||
           construction::location(c)!=sites.sites[construction::enclosure].tile) return false;
#ifdef PG_D1000_RESEARCH_PROBE
        if(c.id>=3) {
            if((s.carrier&&s.carrier!=c.id)||s.mortal_carried||!s.balance) return false;
            const auto n=std::min<unsigned>(carry_capacity,s.balance);
            s.balance=static_cast<std::uint16_t>(s.balance-n);
            s.mortal_carried=static_cast<std::uint8_t>(n);s.carrier=c.id;return true;
        }
#endif
        return collect(s,unsigned(c.id-1));
    }
#ifdef PG_D1000_RESEARCH_PROBE
    const auto held=c.id>=3?(s.carrier==c.id?s.mortal_carried:std::uint8_t{0}):
        (c.id>=1&&c.id<=2?s.carried[unsigned(c.id-1)]:std::uint8_t{0});
#else
    const auto held=c.id>=1&&c.id<=2?s.carried[unsigned(c.id-1)]:std::uint8_t{0};
#endif
    if(task!=Task::apply||!held) return false;
    const auto i=unsigned(field);
    if(construction::location(c)!=sites.sites[construction::field_slot(i)].tile) return false;
    auto& nutrients=farms.crops[i].nutrients;
    // A low-fertility target always has room for a full nutrient unit.
#ifdef PG_D1000_RESEARCH_PROBE
    if(c.id>=3) {
        --s.mortal_carried;
        if(!s.mortal_carried) s.carrier=0;
    } else
#endif
    --s.carried[unsigned(c.id-1)];
    ++s.applied;
    nutrients.fertility+=nutrient_value;nutrients.amended+=nutrient_value;
    return true;
}
}
