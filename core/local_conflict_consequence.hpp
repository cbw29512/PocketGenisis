#pragma once
#include "local_conflict_pairs.hpp"
#include "injury.hpp"
#include "event_magnitude.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "land_movement.hpp"
#include "portable_supplies.hpp"
#endif

namespace genesis::local_conflict {
// Caller selects experimental parameters explicitly. Neither confrontation
// nor a successful opportunity gate by itself is a physical encounter.
struct PhysicalPolicy {
    Policy decisions{};
    unsigned escalation_faces{},maximum_damage{};
};
inline bool valid(const PhysicalPolicy& p) noexcept {
    if(!p.decisions.winning_faces||p.decisions.winning_faces>=faces||
       !p.escalation_faces||p.escalation_faces>=faces||
       !p.maximum_damage||p.maximum_damage>100)return false;
    bool any=false;
    for(auto n:p.decisions.baseline){if(n>100)return false;any|=n!=0;}
    return any;
}
enum class Disposition : std::uint8_t {
    blocked, missed, non_escalating, escalation_missed, injured, fatal
};
inline constexpr std::uint64_t response_domain=UINT64_C(0x434f4e4652455331);
inline constexpr std::uint64_t tile_groups=2*std::uint64_t(width)*height;
#ifdef PG_LAB_COMBINED_CONFLICT_EXPERIMENT
// Early wilderness: low half. Late work: 10 prefix. Final conflict: 11.
// These ordered namespaces also preserve same-tick wound admission order.
inline constexpr std::uint64_t event_namespace=UINT64_C(3)<<62;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
// Reserve upper half of this payload for later strategic war identities.
inline constexpr std::uint64_t event_payload_max=(UINT64_C(1)<<61)-1;
#else
inline constexpr std::uint64_t event_payload_max=(UINT64_C(1)<<62)-1;
#endif
#else
inline constexpr std::uint64_t event_namespace=0,event_payload_max=UINT64_MAX;
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
// A peaceful decision spends one existing movement action. Mutually
// negotiated food yielding may also admit one real ordinary meal for the
// other participant. Late water instead enters existing portable
// custody; the ordinary survival phase owns the eventual drink.
enum class Peace : unsigned { none,retreat,negotiated_yield };
struct PeacefulMove {
    Peace kind{};
    std::uint64_t mover{};
    unsigned destination_plus_one{};
    std::uint64_t food_recipient{};
    unsigned food_before{},food_after{},hunger_before{},hunger_after{};
    std::uint64_t water_recipient{};
    unsigned water_before{},water_after{},carried_before{},carried_after{};
};
inline unsigned retreat_destination(const World& w,const Citizen& c,
        bool water,const founder_policy::Sanctuary* sanctuary) noexcept {
    constexpr int dx[]={-1,1,0,0},dy[]={0,0,-1,1};
    unsigned best=0,stock=0;
    for(unsigned i=0;i<4;++i){
        const int x=int(c.x)+dx[i],y=int(c.y)+dy[i];
        if(!land_walkable(w,x,y)||!sanctuary_step_allowed(w,c.x,c.y,x,y)||
           (sanctuary&&founder_policy::contains(*sanctuary,unsigned(x),unsigned(y))))continue;
        const auto tile=unsigned(y*width+x);
        const auto supply=unsigned(water?w.tiles[tile].water:w.tiles[tile].food);
        if(!best||supply>stock){best=tile+1;stock=supply;}
    }
    return best;
}
#endif
struct EncounterReceipt {
    Pair pair{};
    std::uint64_t tick{},event{};
    PhysicalPolicy policy{};
    std::array<bool,count> actor_available{},other_available{};
    // Raw inputs remain available even when an assessment is blocked.
    personality_policy::Traits actor_traits{},other_traits{};
    unsigned actor_need{},other_need{},actor_health{};
    Receipt actor{};
    Assessment other{};
    Choice other_choice{count};
    unsigned other_roll{no_choice_roll},escalation_roll{no_gate},damage_roll{no_gate};
    unsigned before{},after{},damage{};
    Disposition disposition{Disposition::blocked};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    PeacefulMove peace{};
    unsigned severity_roll{},detail_roll{};
#endif
};
inline bool plan_encounter(const World& w,const Pair& pair,
        const PhysicalPolicy& rules,const std::array<bool,count>& actor_available,
        const std::array<bool,count>& other_available,
        const founder_policy::Sanctuary* sanctuary,EncounterReceipt& result) noexcept {
    result={};
    if(!valid(rules)||!w.tick||w.tick>(event_payload_max-tile_groups)/tile_groups||
       pair.x>=width||pair.y>=height||pair.claimant_count<2||
       w.descendant_count>w.descendants.size()||pair.claimant_count>w.descendant_count||
       pair.actor==pair.other||pair.actor<3||pair.other<3||
       unsigned(pair.resource)>unsigned(Resource::water)||
       (sanctuary&&!founder_policy::valid(*sanctuary)))return false;
    const auto* a=live_citizen(w,pair.actor);const auto* b=live_citizen(w,pair.other);
    Resource ar{},br{};
    if(!a||!b||!claim(w,*a,ar,sanctuary)||!claim(w,*b,br,sanctuary)||
       ar!=pair.resource||br!=pair.resource||a->x!=pair.x||a->y!=pair.y||
       b->x!=pair.x||b->y!=pair.y)return false;
    auto& r=result;r.pair=pair;r.tick=w.tick;r.policy=rules;
    r.actor_available=actor_available;r.other_available=other_available;
    r.actor_traits=a->personality;r.other_traits=b->personality;
    r.actor_health=a->health;
    const bool water=pair.resource==Resource::water;
    r.actor_need=water?a->thirst:a->hunger;r.other_need=water?b->thirst:b->hunger;
    r.event=event_namespace|(w.tick*tile_groups+2*(std::uint64_t(pair.y)*width+pair.x)+
            unsigned(pair.resource)+1);
    r.before=r.after=b->health;
    const Contact ca{pair.actor,pair.other,pair.resource,actor_available};
    const Contact cb{pair.other,pair.actor,pair.resource,other_available};
    r.actor.exposure=assess(w,ca,rules.decisions,sanctuary);
    r.other=assess(w,cb,rules.decisions,sanctuary);
    // Preserve explicit availability even for a blocked proposal.
    if(!r.actor.exposure.admitted||!r.other.admitted)return true;
    // Both parties have already passed admission against the same snapshot.
    // Reuse the exact actor assessment instead of repeating lookup/claims.
    r.actor=detail::evaluate_assessed(w.seed,r.actor.exposure,rules.decisions);
    if(r.actor.gate_roll>=rules.decisions.winning_faces){
        r.disposition=Disposition::missed;return true;
    }
    if(r.actor.choice!=confront){
        r.disposition=Disposition::non_escalating;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(r.actor.choice==retreat){
            const auto destination=retreat_destination(w,*a,water,sanctuary);
            if(destination)r.peace={Peace::retreat,a->id,destination};
            return true;
        }
        // Negotiation requires a real response from the counterparty,
        // rather than treating a one-sided intention as an agreement.
        if(r.actor.choice!=negotiate)return true;
#else
        return true;
#endif
    }
    // Counterparty has a separate personality response, not automatic consent.
    // Only one opportunity gate is drawn for the pair.
    auto primary=event_rng(w.seed,r.actor.exposure);
    Rng rng{primary.next()^response_domain};
    unsigned active=0;std::size_t selected=count;
    for(std::size_t i=0;i<count;++i)if(r.other.distribution.count[i]){++active;selected=i;}
    std::uint32_t die{};
    if(active>1){
        rng.bounded(decision_probability::faces,die);r.other_roll=die;
        if(!decision_probability::select(r.other.distribution,die,selected))return false;
    }
    if(!active||selected>=count)return false;
    r.other_choice=static_cast<Choice>(selected);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(r.other_choice==retreat){
        const auto destination=retreat_destination(w,*b,water,sanctuary);
        if(destination)r.peace={Peace::retreat,b->id,destination};
        r.disposition=Disposition::non_escalating;return true;
    }
    if(r.actor.choice==negotiate){
        if(r.other_choice==negotiate){
            // Both parties consent. The one with lower immediate need
            // yields; canonical actor order resolves an exact tie.
            const auto* yielding=r.actor_need<=r.other_need?a:b;
            const auto destination=retreat_destination(w,*yielding,water,sanctuary);
            if(destination){
                r.peace={Peace::negotiated_yield,yielding->id,destination};
                if(!water){
                    const auto* recipient=yielding==a?b:a;
                    r.peace.food_recipient=recipient->id;
                    r.peace.food_before=1;r.peace.food_after=0;
                    r.peace.hunger_before=recipient->hunger;
                    r.peace.hunger_after=recipient->hunger-12;
                }else if(pollution_exposure::late_collection(w)){
                    const auto* recipient=yielding==a?b:a;
                    if(!portable::negotiated_water_ready(w,*recipient))return false;
                    r.peace.water_recipient=recipient->id;
                    r.peace.water_before=1;r.peace.water_after=0;
                    r.peace.carried_before=0;r.peace.carried_after=1;
                }
            }
        }
        r.disposition=Disposition::non_escalating;return true;
    }
#endif
    if(r.other_choice!=confront){r.disposition=Disposition::non_escalating;return true;}
    rng.bounded(faces,die);r.escalation_roll=die;
    if(die>=rules.escalation_faces){r.disposition=Disposition::escalation_missed;return true;}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // Only mutual confrontation and a successful escalation admit damage.
    // Reuse the same severity/detail law as work and wildlife injury.
    const auto magnitude=event_magnitude::damage(rng,true);
    if(!magnitude.valid())return false;
    r.severity_roll=magnitude.severity;r.detail_roll=magnitude.detail;
    r.damage_roll=magnitude.coordinate();
#else
    rng.bounded(faces,die);r.damage_roll=die;
#endif
    const auto hit=injury::resolve({injury::Source::violence,b->health,
                                 1+r.damage_roll*rules.maximum_damage/faces,false,false});
    r.after=hit.health_after;r.damage=hit.damage;
    r.disposition=r.after?Disposition::injured:Disposition::fatal;
    return true;
}
}
