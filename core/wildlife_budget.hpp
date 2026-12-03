#pragma once
// Included by wildlife.hpp after the existing stock and prey transactions.
namespace genesis::wildlife::budget {
inline constexpr auto weights=ration_weights;
inline unsigned demand(unsigned n,std::size_t k) noexcept {
    return (n*weights[k]+3)/4;
}
inline unsigned supported(unsigned stock,std::size_t k) noexcept {
    return stock*4/weights[k];
}
#ifdef PG_WILDLIFE_PARTIAL_RATION_PROBE
#include "wildlife_ration.hpp"
#endif
using Shares=std::array<unsigned,species_count>;
// Proportional stock allocation with a rotating tie order. Integer shares
// sum to at most available stock and never exceed each group's demand.
inline Shares allocate(const Shares& need,unsigned available,unsigned phase) noexcept {
    Shares share{};unsigned total=0;
    for(auto n:need)total+=n;
    if(!total)return share;
    const auto supply=std::min(total,available);
    unsigned prefix=0;
    for(std::size_t j=0;j<species_count;++j){
        const auto k=(j+phase)%species_count;
        share[k]=(prefix+need[k])*supply/total-prefix*supply/total;
        prefix+=need[k];
    }
    return share;
}
#ifdef PG_WILDLIFE_ACCESS_PROBE
#include "wildlife_condition_allocation.hpp"
#endif
inline unsigned prey_food(WildlifeTile& t,unsigned wanted,Totals& out,unsigned phase) noexcept {
    unsigned obtained=0;
#ifdef PG_WILDLIFE_PREY_SWITCH_PROBE
    // Prefer common local prey; rotate ties deterministically. Visit each
    // species at most once. No population floor: rare prey can still die.
    unsigned visited=0;
#endif
    for(unsigned j=0;j<wolf&&obtained<wanted;++j){
#ifdef PG_WILDLIFE_PREY_SWITCH_PROBE
        std::size_t k=wolf;
        for(unsigned offset=0;offset<wolf;++offset){
            const auto candidate=(offset+phase)%wolf;
            if((visited&(1u<<candidate))||!t.count[candidate])continue;
            if(k==wolf||t.count[candidate]>t.count[k])k=candidate;
        }
        if(k==wolf)break;
        visited|=1u<<k;
#else
        const auto k=(j+phase)%wolf;
#endif
        const auto kills=std::min(unsigned(t.count[k]),(wanted-obtained+yield[k]-1)/yield[k]);
#ifdef PG_WILDLIFE_CONDITION_PROBE
        condition::remove(t,k,kills);
#else
        t.count[k]-=kills;
#endif
        obtained+=kills*yield[k];out.predation+=kills;out.deaths+=kills;
#ifdef PG_WILDLIFE_CAUSE_EVIDENCE
        out.by_species[k].predation+=kills;
#endif
    }
    return std::min(obtained,wanted); // unused yield is not granted to another consumer
}
#ifdef PG_WILDLIFE_ENCOUNTER_PROBE
#if !defined(PG_WILDLIFE_CONDITION_PROBE) || !defined(PG_WILDLIFE_AGE_PROBE)
#error "Encounter model requires cohort condition and maturation"
#endif
#include "wildlife_encounter.hpp"
#endif
inline unsigned loss(unsigned n,unsigned fed,std::uint64_t tick,std::size_t i,std::size_t k) noexcept {
    const unsigned unfed=n-fed;
    return unfed/8+unsigned((tick/600+i+k)%8<unfed%8);
}
#ifdef PG_WILDLIFE_CAUSE_EVIDENCE
// Attribute observed deaths to the limiting supplies, not hypothetical
// physiological diagnoses. Split joint shortages as their own category.
inline void record_shortage(Totals& out,std::size_t k,unsigned n,
                            unsigned food_supported,unsigned water_supported,
                            unsigned lost) noexcept {
    const unsigned food_gap=n-std::min(n,food_supported);
    const unsigned water_gap=n-std::min(n,water_supported);
    auto& e=out.by_species[k];
    if(food_gap&&water_gap)e.both+=lost;
    else if(food_gap)e.food+=lost;
    else if(water_gap)e.water+=lost;
    else e.unclassified+=lost;
}
#endif
inline void debit(Tile& r,Totals& out,unsigned food,unsigned water) noexcept {
    r.food-=food;r.water-=water;out.food+=food;out.water+=water;
}
#ifdef PG_ROOTED_FORAGE_PROBE
inline void debit_plant(WildlifeTile& t,Tile& r,Totals& out,std::size_t k,unsigned food,unsigned water) noexcept {
    if(forage::uses_forage(k)){
        t.forage_stock-=food;out.forage_eaten+=food;debit(r,out,0,water);
    }else debit(r,out,food,water);
}
#endif
inline void pulse(WildlifeTile& t,Tile& r,Totals& out,std::uint64_t tick,std::size_t i
#ifdef PG_ANNUAL_WORLD_EVENT_PROBE
                  ,unsigned annual_birth_percent=100
#endif
                  ) noexcept {
#ifdef PG_WILDLIFE_CONDITION_PROBE
    // A ration is first spent on maintenance; real excess can rebuild
    // bounded body reserves. Both food and water are independently finite.
    const auto settle=[&](std::size_t k,unsigned food,unsigned drink) noexcept {
        const unsigned n=t.count[k],need=n*weights[k];
        const auto f=condition::balance(t.food_reserve[k],food,need,condition::food_pulses);
        const auto h=condition::balance(t.water_reserve[k],drink,need,condition::water_pulses);
        const auto lost=condition::mortality(std::max(f,h),weights[k],tick,i,k);
        condition::remove(t,k,lost);out.deaths+=lost;
#ifdef PG_WILDLIFE_CAUSE_EVIDENCE
        auto& e=out.by_species[k];
        if(f&&h)e.both+=lost;
        else if(f)e.food+=lost;
        else if(h)e.water+=lost;
        else e.unclassified+=lost;
#endif
        return !f&&!h;
    };
#endif
#ifdef PG_WILDLIFE_AGE_PROBE
    for(std::size_t k=0;k<species_count;++k)age::mature(t,k,tick);
#endif
    Shares plants{},water{},fully{};
#ifdef PG_WILDLIFE_ACCESS_PROBE
    Shares maintenance{},food_urgent{},water_urgent{};
#endif
    for(std::size_t k=0;k<species_count;++k){
#ifdef PG_WILDLIFE_CONDITION_PROBE
        const auto need=t.count[k]*weights[k];
#ifdef PG_WILDLIFE_ACCESS_PROBE
        maintenance[k]=(need+3)/4;
        const auto food_gap=need>t.food_reserve[k]?need-t.food_reserve[k]:0u;
        const auto water_gap=need>t.water_reserve[k]?need-t.water_reserve[k]:0u;
        food_urgent[k]=(food_gap+3)/4;water_urgent[k]=(water_gap+3)/4;
#endif
        water[k]=condition::request(need,t.water_reserve[k],condition::water_pulses);
        if(k<wolf)plants[k]=condition::request(need,t.food_reserve[k],condition::food_pulses);
#else
        water[k]=demand(t.count[k],k);
        if(k<wolf)plants[k]=water[k];
#endif
    }
    const auto phase=unsigned((tick/600+i)%species_count);
#ifdef PG_ROOTED_FORAGE_PROBE
    Shares rooted{},edible=plants;
    for(std::size_t k=0;k<wolf;++k)if(forage::uses_forage(k)){
        rooted[k]=plants[k];edible[k]=0;
    }
#ifdef PG_WILDLIFE_ACCESS_PROBE
    auto plant_share=allocate_condition(edible,maintenance,food_urgent,r.food,phase);
    const auto rooted_share=allocate_condition(rooted,maintenance,food_urgent,t.forage_stock,phase);
#else
    auto plant_share=allocate(edible,r.food,phase);
    const auto rooted_share=allocate(rooted,t.forage_stock,phase);
#endif
    for(std::size_t k=0;k<wolf;++k)plant_share[k]+=rooted_share[k];
#else
    const auto plant_share=allocate(plants,r.food,phase);
#endif
#ifdef PG_WILDLIFE_ACCESS_PROBE
    const auto water_share=allocate_condition(water,maintenance,water_urgent,r.water,phase);
#else
    const auto water_share=allocate(water,r.water,phase);
#endif
    // All existing herbivores feed before births. Neither species order nor
    // an early birth can consume another group's allocated share.
    for(std::size_t k=0;k<wolf;++k){
#ifdef PG_WILDLIFE_CONDITION_PROBE
        debit_plant(t,r,out,k,plant_share[k],water_share[k]);
        fully[k]=settle(k,plant_share[k],water_share[k]);
#else
        const unsigned n=t.count[k];
#ifdef PG_WILDLIFE_PARTIAL_RATION_PROBE
        // Both actual allocations are consumed independently. Inadequate
        // water does not make already available food disappear (or vice versa).
#ifdef PG_ROOTED_FORAGE_PROBE
        debit_plant(t,r,out,k,plant_share[k],water_share[k]);
#else
        debit(r,out,plant_share[k],water_share[k]);
#endif
        fully[k]=plant_share[k]>=plants[k]&&water_share[k]>=water[k];
        const auto lost=ration_loss(n,k,plant_share[k],water_share[k],tick,i);
        t.count[k]-=lost;out.deaths+=lost;
#else
        const unsigned fed=std::min({n,supported(plant_share[k],k),supported(water_share[k],k)});
#ifdef PG_ROOTED_FORAGE_PROBE
        debit_plant(t,r,out,k,demand(fed,k),demand(fed,k));
#else
        debit(r,out,demand(fed,k),demand(fed,k));
#endif
        fully[k]=fed==n;
        const auto lost=loss(n,fed,tick,i,k);t.count[k]-=lost;out.deaths+=lost;
#endif
#ifdef PG_WILDLIFE_CAUSE_EVIDENCE
        record_shortage(out,k,n,supported(plant_share[k],k),supported(water_share[k],k),lost);
#endif
#endif
    }
#ifdef PG_WILDLIFE_ENCOUNTER_PROBE
    // Derived, local RNG: no extra persistent state or Pixel RNG draws.
    // Both feeding and recruitment share a single per-pulse time budget.
    std::array<unsigned,2> attempts{{t.count[wolf],t.count[bear]}};
    const auto key=tick^((i+1)*0x9e3779b97f4a7c15ULL);
    std::array<Rng,2> hunters{{Rng{key^0x574f4c465f48554eULL},Rng{key^0x424541525f48554eULL}}};
#endif
    for(std::size_t j=0;j<2;++j){
        const auto k=wolf+(j+phase)%2;
#ifdef PG_WILDLIFE_CONDITION_PROBE
        const auto wanted=condition::request(t.count[k]*weights[k],t.food_reserve[k],condition::food_pulses);
#ifdef PG_WILDLIFE_ENCOUNTER_PROBE
        const auto hunted=encounter::hunt(t,wanted,out,attempts[k-wolf],hunters[k-wolf]);
#else
        const auto hunted=prey_food(t,wanted,out,phase);
#endif
        const auto plants_eaten=k==bear?std::min(wanted-hunted,unsigned(r.food)):0;
        debit(r,out,plants_eaten,water_share[k]);
        fully[k]=settle(k,hunted+plants_eaten,water_share[k]);
#else
        const unsigned n=t.count[k],can_water=std::min(n,supported(water_share[k],k));
        const auto wanted=demand(can_water,k);
        const auto hunted=prey_food(t,wanted,out,phase);
        const auto plants_eaten=k==bear?std::min(wanted-hunted,unsigned(r.food)):0;
        const auto fed=std::min(can_water,supported(hunted+plants_eaten,k));
        debit(r,out,plants_eaten,demand(fed,k));
        fully[k]=fed==n;
        const auto lost=loss(n,fed,tick,i,k);t.count[k]-=lost;out.deaths+=lost;
#ifdef PG_WILDLIFE_CAUSE_EVIDENCE
        // Predators hunt only up to their water-limited demand. A food
        // shortage below that demand is observable; beyond it is unknown.
        record_shortage(out,k,n,hunted+plants_eaten<wanted?fed:n,can_water,lost);
#endif
#endif
    }
    // Preserve existing breeding opportunities. Populations may boom or
    // crash: recruitment is limited by current actual food/water only,
    // not predicted future reserves or a desired population.
    for(std::size_t j=0;j<species_count;++j){
        const auto k=(j+phase)%species_count;
        const unsigned n=t.count[k];
        if(!fully[k]||n<2||!breeding_due(k,tick,i))continue;
#ifdef PG_WILDLIFE_CONDITION_PROBE
        // Reproduction requires current energetic condition, not merely
        // the absence of an uncovered deficit on this feeding pulse.
        if(t.food_reserve[k]<n*weights[k]||t.water_reserve[k]<n*weights[k])continue;
#endif
        unsigned requested=
#ifdef PG_WILDLIFE_AGE_PROBE
            age::recruits(age::adults(t,k),group_limit-n,k,tick,i);
#else
            candidate_offspring(n,group_limit,k);
#endif
#ifdef PG_ANNUAL_WORLD_EVENT_PROBE
        requested=std::min(group_limit-n,annual_world::recruitment(requested,annual_birth_percent,tick,i,k));
#endif
        unsigned wanted=std::min(requested,supported(r.water,k));
        if(k<wolf)wanted=std::min(wanted,supported(
#ifdef PG_ROOTED_FORAGE_PROBE
            forage::uses_forage(k)?t.forage_stock:r.food,
#else
            r.food,
#endif
            k));
        else {
            unsigned energy=0;
            for(std::size_t m=0;m<wolf;++m)energy+=t.count[m]*yield[m];
            wanted=std::min(wanted,supported(energy,k));
        }
        if(!wanted)continue;
        auto cost=demand(wanted,k);
        if(k<wolf){
#ifdef PG_ROOTED_FORAGE_PROBE
            debit_plant(t,r,out,k,cost,cost);
#else
            debit(r,out,cost,cost);
#endif
        }
        else {
#ifdef PG_WILDLIFE_ENCOUNTER_PROBE
            const auto hunted=encounter::hunt(t,cost,out,attempts[k-wolf],hunters[k-wolf]);
            wanted=std::min(wanted,supported(hunted,k));
            cost=demand(wanted,k);
            out.hunt_unused+=hunted-cost;
            if(!wanted)continue;
#else
            prey_food(t,cost,out,phase);
#endif
            debit(r,out,0,cost);
        }
        t.count[k]+=wanted;out.births+=wanted;
#ifdef PG_WILDLIFE_AGE_PROBE
        t.young[k]+=wanted;
#endif
#ifdef PG_WILDLIFE_CAUSE_EVIDENCE
        out.by_species[k].births+=wanted;
#endif
    }
}
} // namespace genesis::wildlife::budget
