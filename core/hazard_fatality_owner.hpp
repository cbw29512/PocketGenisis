#pragma once
#include "hazard_death.hpp"
#include "founder_policy.hpp"
#include <array>
#include <bitset>

namespace genesis::hazard_death {
// Transient, stable-slot ownership before mortality compaction. An admitted
// caller supplies an admitted physical injury, not a named event.
// The source is accepted only when its archive schema is compiled in.
inline constexpr bool enabled(Cause cause) noexcept {
    return unsigned(cause)>=7&&unsigned(cause)<=death_cause_count;
}
// Optional nonfatal admission seam. The callback reserves and commits
// attributed wound state before the already-validated health assignment.
// It must leave state unchanged on refusal; the default preserves gameplay.
struct NoWoundAdmission {
    bool operator()(const World&,const Citizen&,std::uint64_t,
                    const injury::Receipt&) const noexcept {return true;}
};
// A source that already owns a raw damage face can forward it to a
// recovery admission policy without another roll or a global binding.
struct NoRawWoundAdmission {
    bool operator()(const World&,const Citizen&,std::uint64_t,
                    const injury::Receipt&,unsigned) const noexcept {return true;}
};
class HazardFatalities {
    std::bitset<descendant_capacity> present_{};
    std::array<Record,descendant_capacity> records_{};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    std::array<DeathEventKind,descendant_capacity> event_kinds_{};
#endif
public:
    bool has(std::size_t slot) const noexcept {
        return slot<present_.size()&&present_[slot];
    }
    bool beyond(std::size_t count) const noexcept {
        return count>present_.size()||(present_>>count).any();
    }
    bool matches(const World& w,std::size_t slot) const noexcept {
        if(slot>=w.descendant_count||!has(slot))return false;
        const auto& c=w.descendants[slot];const auto& r=records_[slot];
        return valid(r)&&enabled(r.cause)&&r.tick==w.tick&&
            r.pixel_id==c.id&&r.x==c.x&&r.y==c.y&&!c.health;
    }
    const Record* record(std::size_t slot) const noexcept {
        return has(slot)?&records_[slot]:nullptr;
    }
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    DeathEventKind event_kind(std::size_t slot) const noexcept {
        return has(slot)?event_kinds_[slot]:DeathEventKind::none;
    }
#endif
    // Reuse common injury arithmetic, including protection and saturation.
    // A receipt from another actor/tick cannot be used to mutate this actor.
    // The actual exposure owner still verifies local conditions and dice
    // before supplying requested damage.
    template<class WoundAdmission=NoWoundAdmission>
    bool apply(World& w,std::size_t slot,std::uint64_t event_id,injury::Source source,
               unsigned damage,bool protect_watchers,const founder_policy::Sanctuary* sanctuary,
               const WoundAdmission& admit={}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
               ,DeathEventKind kind=DeathEventKind::hazard
#endif
               ) noexcept {
        if(!enabled(from_source(source)))return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(kind==DeathEventKind::none||!valid_death_event(
            static_cast<DeathCause>(from_source(source)),kind,event_id))return false;
#endif
        if(slot>=w.descendant_count||slot>=descendant_capacity||has(slot)||!event_id||!w.tick)
            return false;
        auto& c=w.descendants[slot];
        if(c.id<3||!c.health||c.birth_tick>w.tick||c.x>=width||c.y>=height||!damage||
           founder_policy::protected_citizen(c,w.tick,protect_watchers)||
           (sanctuary&&founder_policy::contains(*sanctuary,c.x,c.y)))return false;
        const auto hit=injury::resolve({source,c.health,damage,false,false});
        if(hit.outcome==injury::Outcome::fatal){
            Record evidence{};
            if(!propose(c,event_id,w.tick,hit,false,evidence))return false;
            records_[slot]=evidence;present_.set(slot);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            event_kinds_[slot]=kind;
#endif
        }else if(hit.outcome!=injury::Outcome::injured||!admit(w,c,event_id,hit))return false;
        c.health=static_cast<std::uint8_t>(hit.health_after);
        return true;
    }
    // Preserve the qualified wildlife call site and its exact behavior.
    bool apply(World& w,std::size_t slot,std::uint64_t event_id,unsigned damage,
               bool protect_watchers,const founder_policy::Sanctuary* sanctuary) noexcept {
        return apply(w,slot,event_id,injury::Source::wildlife,damage,protect_watchers,sanctuary);
    }
};
using WildlifeFatalities=HazardFatalities;
}
