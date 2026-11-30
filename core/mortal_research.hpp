#pragma once
#include "discovery.hpp"
#include "population.hpp"

namespace genesis::discovery {
// Disposable migration candidate: stable owner identity, existing rule catalog,
// costs and probability. Not yet embedded in integrated State/checkpoints.
// The caller supplies the actual owner's book; no global/shared knowledge.
struct MortalExperiment {
    std::uint64_t owner_id{},last_work_tick{};
    knowledge::Id technology_id{};
    unsigned work{};
    bool active{};
};
inline bool mortal_available(const Citizen& c,std::uint64_t tick) noexcept {
    return c.id>2&&c.birth_tick<=tick&&life_stage(c,tick)>=LifeStage::adult&&available(c);
}
template<std::size_t N>
inline bool eligible_book(const knowledge::Book<N>& book,Tech tech) noexcept {
    if(unsigned(tech)>=unsigned(tech_count)||book.contains(stable_id(tech))||
       book.size()>=book.capacity())return false;
    for(unsigned i=0;i<tech_count;++i){
        const auto prerequisite=static_cast<Tech>(i);
        if((rules[tech].prerequisites&tech_bit(prerequisite))&&
           !book.contains(stable_id(prerequisite)))return false;
    }
    return true;
}
template<std::size_t N>
inline bool can_start_mortal(const World& w,const Citizen& c,
                             const knowledge::Book<N>& book,Tech tech) noexcept {
    return mortal_available(c,w.tick)&&c.x<width&&c.y<height&&
           eligible_book(book,tech)&&
           affordable(w.tiles[std::size_t(c.y)*width+c.x],rules[tech]);
}
// Bind the knowledge input to its stable owner; fail closed on mismatched IDs.
// The owner book must be authoritative (not a temporary copy).
template<std::size_t N>
struct PersonalKnowledge {
    std::uint64_t owner_id{};
    knowledge::Book<N> book{};
};

template<std::size_t N>
inline Event begin_mortal(World& w,MortalExperiment& job,PersonalKnowledge<N>& person,
                          knowledge::Id technology) noexcept {
    if(job.active)return {};
    const auto* c=live_citizen(w,person.owner_id);
    const auto tech=legacy_tech(technology);
    if(!c||!can_start_mortal(w,*c,person.book,tech))return {};
    auto& tile=local(w,*c);const auto& rule=rules[tech];
    tile.wood-=rule.wood;tile.stone-=rule.stone;tile.food-=rule.food;
    job={c->id,w.tick,technology,0,true};
    return {EventKind::started,static_cast<std::uint8_t>(tech),c->id};
}
template<std::size_t N>
inline Event progress_mortal(World& w,MortalExperiment& job,PersonalKnowledge<N>& person,
                             std::array<Record,tech_count>& first) noexcept {
    if(!job.active||person.owner_id!=job.owner_id)return {};
    const auto tech=legacy_tech(job.technology_id);
    const auto* c=live_citizen(w,job.owner_id);
    const auto emit=[&](EventKind kind) noexcept {
        job.active=false;return Event{kind,static_cast<std::uint8_t>(tech),job.owner_id};
    };
    // Death is resolved by ID lookup rather than a shifted descendant slot.
    if(!c||!c->health||unsigned(tech)>=unsigned(tech_count)||
       !eligible_book(person.book,tech))return emit(EventKind::abandoned);
    if(w.tick<=job.last_work_tick)return {};
    if(!mortal_available(*c,w.tick)){
        if(w.tick-job.last_work_tick>=stall_limit)return emit(EventKind::abandoned);
        return {};
    }
    job.last_work_tick=w.tick;
    if(++job.work<work_required)return {};
    std::uint32_t roll{};w.streams[research].bounded(100,roll);
    if(roll>=chance(*c,tech,w.tick))return emit(EventKind::failed);
    if(person.book.insert(job.technology_id)!=knowledge::Insert::added)
        return emit(EventKind::abandoned);
    const bool novel=!first[tech].founder;
    if(novel)first[tech]={w.tick,c->id};
    return emit(novel?EventKind::discovered:EventKind::learned);
}
}
