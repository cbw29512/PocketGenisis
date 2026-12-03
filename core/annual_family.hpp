#pragma once
#ifndef PG_AGE_FERTILITY_LAB_PROBE
#error "Annual mortal conception requires age fertility"
#endif
#include "age_fertility.hpp"
#include "parent_tiles.hpp"
#ifdef PG_REPRODUCTIVE_DRIVE_PROBE
#include "reproductive_drive.hpp"
#endif

namespace genesis::annual_family {
inline constexpr std::uint64_t interval=600;
inline constexpr unsigned slots=static_cast<unsigned>(ticks_per_year/interval);
static_assert(ticks_per_year%interval==0&&slots>0);
inline constexpr unsigned base_faces=250; // Provisional annual initiation odds.
inline constexpr std::uint64_t year_at(std::uint64_t tick) noexcept {
    return tick?(tick-1)/ticks_per_year+1:0;
}
// Stable dates stagger adults across existing biological pulses. No new
// Citizen timer, random scheduling state or tick-by-tick decision draw.
inline constexpr unsigned slot(std::uint64_t seed,std::uint64_t id,std::uint64_t year) noexcept {
    return unsigned((seed%slots+id%slots+(year?year-1:0)%slots)%slots)+1;
}
inline constexpr bool due(std::uint64_t seed,std::uint64_t id,std::uint64_t tick) noexcept {
    return id>=3&&tick&&tick%interval==0&&
        unsigned((tick-1)%ticks_per_year/interval)+1==slot(seed,id,year_at(tick));
}
inline unsigned chance(const Citizen& a,const Citizen& b,std::uint64_t tick) noexcept {
    const auto fertility=age_fertility::pair(
        age_fertility::for_parent(a.id,a.birth_tick,tick,ticks_per_year),
        age_fertility::for_parent(b.id,b.birth_tick,tick,ticks_per_year));
    // Keep the existing motivation curve when that profile is enabled.
    // A single d1000 draw combines local conditions and age, without
    // a second fertility draw. The midpoint is the 250-face baseline.
#ifdef PG_REPRODUCTIVE_DRIVE_PROBE
    const auto base=reproductive_drive::chance(a,b)*10u;
#else
    constexpr auto base=base_faces;
#endif
    return (base*fertility+age_fertility::scale/2)/age_fertility::scale;
}
inline Rng local_rng(std::uint64_t seed,std::uint64_t id,std::uint64_t year,
                     std::uint64_t domain) noexcept {
    Rng source{seed^domain};Rng individual{source.next()^id};
    return Rng{individual.next()^year};
}
inline unsigned roll(std::uint64_t seed,std::uint64_t id,std::uint64_t year) noexcept {
    auto rng=local_rng(seed,id,year,UINT64_C(0x414e4e46414d3031));
    std::uint32_t value{};rng.bounded(1000,value);return value;
}
// At most five clipped row ranges for the existing radius-two neighborhood.
// Select a randomized starting candidate, then skip self or newly busy slots.
// No all-world pair enumeration, rejection loop or extra map-sized storage.
inline std::size_t partner(const detail::ParentTiles& index,const Citizen& c,
                           std::size_t self,const std::array<bool,live_capacity>& busy,
                           std::uint64_t seed,std::uint64_t year) noexcept {
    struct Range{std::size_t start{},count{};};
    std::array<Range,5> rows{};std::size_t count=0,total=0;
    detail::local_rows(c,2,[&](std::uint16_t first,std::uint16_t last) noexcept {
        const auto end=index.keys.begin()+index.count;
        const auto lo=std::lower_bound(index.keys.begin(),end,std::uint32_t(first)<<16);
        const auto hi=std::upper_bound(lo,end,(std::uint32_t(last)<<16)|0xffffu);
        const auto n=std::size_t(hi-lo);
        if(n){rows[count++]={std::size_t(lo-index.keys.begin()),n};total+=n;}
    });
    if(total<=1)return live_capacity;
    auto rng=local_rng(seed,c.id,year,UINT64_C(0x414e4e5041495231));
    std::uint32_t offset{};rng.bounded(static_cast<std::uint32_t>(total),offset);
    std::size_t row=0,pos=offset;
    while(pos>=rows[row].count){pos-=rows[row].count;++row;}
    for(std::size_t visited=0;visited<total;++visited){
        const auto candidate=std::size_t(index.keys[rows[row].start+pos]&0xffffu);
        if(candidate!=self&&!busy[candidate])return candidate;
        if(++pos==rows[row].count){pos=0;if(++row==count)row=0;}
    }
    return live_capacity;
}
template<class Admission,class Eligible>
inline void attempt(World& w,const Admission& admit,const Eligible& eligible) noexcept {
    if(!w.tick||w.tick%interval||w.tick>std::numeric_limits<std::uint64_t>::max()-gestation_ticks)return;
#ifdef PG_REPRODUCTIVE_DRIVE_PROBE
    // Preserve the existing motivation update cadence, including when
    // gestation capacity is temporarily exhausted.
    reproductive_drive::advance(w);
#endif
    const auto viable=[&](const Citizen& c) noexcept {
        if(!admit(c)||!eligible(c,w.tick))return false;
#ifdef PG_REPRODUCTIVE_DRIVE_PROBE
        return reproductive_drive::viable(w,c);
#else
        return true;
#endif
    };
    const auto room=[&]() noexcept {
        return w.pregnancy_count<std::numeric_limits<std::uint64_t>::max()-w.next_citizen_id&&
               w.pregnancy_count<pregnancy_capacity&&
               w.descendant_count+w.pregnancy_count<descendant_capacity&&
               w.descendant_count+w.archive_count+w.pregnancy_count<history_capacity;
    };
    if(!room())return;
    std::array<bool,live_capacity> busy{};
    for(std::size_t i=0;i<w.pregnancy_count;++i){
        const auto& p=w.pregnancies[i];
        const auto a=live_slot(w,p.parent1),b=live_slot(w,p.parent2);
        if(a==live_capacity||b==live_capacity)return;
        busy[a]=busy[b]=true;
    }
    // Transitional full-lab founding/recovery bridge. The integrated
    // economy does not yet own a Sanctuary; keep the existing founder
    // conception transaction only when fewer than two living mortals can
    // reach reproductive adulthood. Never reset the world or grant births.
    // A true Garden caller rejects both founders via its admission policy.
    if(!busy[0]&&!busy[1]&&viable(w.founders[0])&&viable(w.founders[1])&&
       std::abs(int(w.founders[0].x)-int(w.founders[1].x))+
       std::abs(int(w.founders[0].y)-int(w.founders[1].y))<=2){
        unsigned future=0;
        for(std::size_t i=0;i<w.descendant_count&&future<2;++i){
            const auto& c=w.descendants[i];
            if(c.health&&c.birth_tick<=w.tick&&life_stage(c,w.tick)<LifeStage::elder)++future;
        }
        if(future<2){
            std::uint32_t value{};
#ifdef PG_REPRODUCTIVE_DRIVE_PROBE
            const bool success=w.streams[reproduction].bounded(100,value)&&
                value<reproductive_drive::chance(w.founders[0],w.founders[1]);
#else
            const bool success=w.streams[reproduction].bounded(4,value)&&value==0;
#endif
            if(success){
                w.pregnancies[w.pregnancy_count++]={1,2,w.tick+gestation_ticks};
#ifdef PG_REPRODUCTIVE_DRIVE_PROBE
                reproductive_drive::conceived(w.founders[0]);
                reproductive_drive::conceived(w.founders[1]);
#endif
                busy[0]=busy[1]=true;
                if(!room())return;
            }
        }
    }
    detail::ParentTiles index{};
    const auto year=year_at(w.tick);
    bool has_due=false;
    for(std::size_t i=0;i<w.descendant_count;++i){
        const auto& c=w.descendants[i];const auto s=i+2;
        if(busy[s]||!viable(c)||
           !age_fertility::for_parent(c.id,c.birth_tick,w.tick,ticks_per_year)){
            busy[s]=true;continue;
        }
        index.add(c,s);has_due=has_due||due(w.seed,c.id,w.tick);
    }
    if(!has_due||index.count<2)return;
    index.sort();
    // Each eligible mortal may initiate once per calendar year. A passive
    // partner may be selected on a different date if not already gestating.
    // The existing gestation transaction, not a population quota, limits births.
    for(std::size_t i=0;i<w.descendant_count&&room();++i){
        const auto& c=w.descendants[i];const auto s=i+2;
        if(busy[s]||!due(w.seed,c.id,w.tick))continue;
        const auto other=partner(index,c,s,busy,w.seed,year);
        if(other==live_capacity)continue;
        const auto& b=w.descendants[other-2];
        if(roll(w.seed,c.id,year)>=chance(c,b,w.tick))continue;
        w.pregnancies[w.pregnancy_count++]={std::min(c.id,b.id),std::max(c.id,b.id),
                                            w.tick+gestation_ticks};
#ifdef PG_REPRODUCTIVE_DRIVE_PROBE
        reproductive_drive::conceived(w.descendants[i]);
        reproductive_drive::conceived(w.descendants[other-2]);
#endif
        busy[s]=busy[other]=true;
    }
}
}
