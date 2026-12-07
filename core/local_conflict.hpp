#pragma once
#include "population.hpp"
#include "founder_policy.hpp"
#include "resource_search.hpp"
#include "survival_priority.hpp"
#include "personality_policy.hpp"

namespace genesis::local_conflict {
// A deliberately narrow candidate: two local living adults need the same
// final natural portion. This is not proof of disagreement or violence.
// The authoritative scheduler must establish action availability and cannot
// interpret co-location, an empty tile or this receipt as an actual injury.
enum class Resource : std::uint8_t { food, water };
enum Choice : std::uint8_t { retreat, negotiate, confront, count };
inline constexpr unsigned version=1,faces=1000,no_gate=faces;
inline constexpr unsigned no_choice_roll=decision_probability::faces;
inline constexpr std::uint64_t domain=UINT64_C(0x4c4f43414c434631);
struct Policy {
    unsigned winning_faces{}; // Explicit experimental coefficient; no default.
    std::array<unsigned,count> baseline{};
};
struct Contact {
    std::uint64_t actor{},other{};
    Resource resource{};
    std::array<bool,count> available{};
};
struct Assessment {
    bool admitted{};
    std::uint64_t tick{},actor{},other{};
    unsigned x{},y{},stock{},actor_need{},other_need{};
    Resource resource{};
    personality_policy::Traits personality{};
    decision_probability::ChoiceWeights<count> inputs{};
    decision_probability::Distribution<count> distribution{};
};
struct Receipt {
    Assessment exposure{};
    unsigned winning_faces{},gate_roll{no_gate},choice_roll{no_choice_roll};
    Choice choice{count};
};
inline bool participant(const Citizen& c,std::uint64_t tick,
                        const founder_policy::Sanctuary* sanctuary) noexcept {
    return c.id>=3&&c.health&&c.health<=100&&c.birth_tick<=tick&&
        c.x<width&&c.y<height&&c.hunger<=100&&c.thirst<=100&&
        c.action==Action::idle&&life_stage(c,tick)>=LifeStage::adult&&
        personality_policy::valid(c.personality)&&
        !founder_policy::protected_citizen(c,tick,true)&&
        !(sanctuary&&founder_policy::contains(*sanctuary,c.x,c.y));
}
inline bool has_portion(const Citizen& c,bool water,std::uint64_t tick) noexcept {
#ifdef PG_PORTABLE_SUPPLIES_PROBE
    return water?c.carried.water!=0:(c.carried.food&&c.carried.food_until>tick);
#else
    (void)c;(void)water;(void)tick;return false;
#endif
}
// Shared claim predicate for both explicit contact and bounded pair discovery.
inline bool claim(const World& w,const Citizen& c,Resource& resource,
                  const founder_policy::Sanctuary* sanctuary) noexcept {
    if(!participant(c,w.tick,sanctuary))return false;
    const auto tile=std::size_t(c.y)*width+c.x;
    if(!resource_accessible(w,tile))return false;
    const bool water=priority::water_first(c);
    if((water?c.thirst:c.hunger)<12||has_portion(c,water,w.tick))return false;
    if((water?w.tiles[tile].water:w.tiles[tile].food)!=1)return false;
    resource=water?Resource::water:Resource::food;
    return true;
}
inline Assessment assess(const World& w,const Contact& c,const Policy& p,
                         const founder_policy::Sanctuary* sanctuary=nullptr) noexcept {
    if(!w.tick||w.descendant_count>w.descendants.size()||c.actor==c.other||
       c.actor<3||c.other<3||unsigned(c.resource)>unsigned(Resource::water)||
       !p.winning_faces||p.winning_faces>=faces||
       (sanctuary&&!founder_policy::valid(*sanctuary)))return {};
    const auto* a=live_citizen(w,c.actor);const auto* b=live_citizen(w,c.other);
    Resource ar{},br{};
    if(!a||!b||!claim(w,*a,ar,sanctuary)||!claim(w,*b,br,sanctuary)||
       ar!=c.resource||br!=c.resource||a->x!=b->x||a->y!=b->y)return {};
    const bool water=c.resource==Resource::water;
    const unsigned na=water?a->thirst:a->hunger,nb=water?b->thirst:b->hunger;
    constexpr unsigned stock=1; // Both claims independently verified the stock.
    Assessment out{};
    using I=personality_policy::Intent;
    constexpr std::array<I,count> intents{{I::retreat,I::negotiate,I::confront}};
    out.inputs=personality_policy::inputs(intents,p.baseline,c.available,a->personality,
                                         personality_policy::Baseline::trait_free);
    out.distribution=decision_probability::allocate(out.inputs);
    if(!out.distribution.valid)return {};
    out.admitted=true;out.tick=w.tick;out.actor=a->id;out.other=b->id;
    out.x=a->x;out.y=a->y;out.stock=stock;out.actor_need=na;out.other_need=nb;
    out.resource=c.resource;out.personality=a->personality;return out;
}
inline Rng event_rng(std::uint64_t seed,const Assessment& a) noexcept {
    // Private replay domain; do not consume the survival or research streams.
    Rng x{seed^domain};Rng y{x.next()^a.actor};Rng z{y.next()^a.other};
    Rng t{z.next()^a.tick};return Rng{t.next()^unsigned(a.resource)};
}
namespace detail {
// Internal path consumes the assessment already produced from this immutable
// phase snapshot. The public entry still performs all admission checks.
inline Receipt evaluate_assessed(std::uint64_t seed,const Assessment& a,const Policy& p) noexcept {
    Receipt r{};r.exposure=a;
    if(!r.exposure.admitted)return r;
    r.winning_faces=p.winning_faces;
    auto rng=event_rng(seed,r.exposure);
    std::uint32_t die{};rng.bounded(faces,die);r.gate_roll=die;
    if(die>=p.winning_faces)return r;
    unsigned active=0;std::size_t only=count;
    for(std::size_t i=0;i<count;++i)if(r.exposure.distribution.count[i]){++active;only=i;}
    if(active==1){r.choice=static_cast<Choice>(only);return r;}
    rng.bounded(decision_probability::faces,die);
    std::size_t selected=count;
    if(decision_probability::select(r.exposure.distribution,die,selected)){
        r.choice_roll=die;r.choice=static_cast<Choice>(selected);
    }
    return r;
}
} // namespace detail
inline Receipt evaluate(const World& w,const Contact& c,const Policy& p,
                        const founder_policy::Sanctuary* sanctuary=nullptr) noexcept {
    return detail::evaluate_assessed(w.seed,assess(w,c,p,sanctuary),p);
}
}
