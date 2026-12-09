#pragma once
#include "personality_live_candidate.hpp"
#include "personality_event_replay.hpp"

namespace genesis::personality_development::parenthood {
inline constexpr unsigned version=1,significance=50;
// Reserve upper-half source IDs for live delivery identities; other event
// owners must use disjoint namespaces before any additional activation.
inline constexpr std::uint64_t source_tag=UINT64_C(1)<<63;
using Batch=std::array<Receipt,2>;
using Sink=bool(*)(void*,const Batch&,unsigned) noexcept;
inline Sink sink=nullptr;
inline void* context=nullptr;
inline bool failed=false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
using Prior=bool(*)(const void*,const Citizen&,std::uint64_t) noexcept;
inline Prior prior=nullptr;
inline const void* prior_context=nullptr;
// Bind only for the actual lifecycle call; never retain a stale batch
// between ticks, worlds or restored checkpoints.
class PriorScope {
    Prior saved_{prior};
    const void* saved_context_{prior_context};
public:
    PriorScope(Prior fn,const void* data) noexcept {prior=fn;prior_context=data;}
    PriorScope(const PriorScope&)=delete;
    PriorScope& operator=(const PriorScope&)=delete;
    ~PriorScope(){prior=saved_;prior_context=saved_context_;}
};
#endif
// Called exactly once by the authoritative successful delivery path,
// before parental mortality compaction. No I/O or allocation in the tick.
inline void delivery(World& w,const Citizen& child,Citizen& a,Citizen& b) noexcept {
    if(failed||!child.health||child.birth_outcome==BirthOutcome::fatal)return;
    if(a.id<3&&b.id<3)return;
    if(child.id<3||child.id>=source_tag||child.birth_tick!=w.tick||
       live_citizen(w,child.id)!=&child||
       child.parent1!=a.id||child.parent2!=b.id||a.id==b.id){failed=true;return;}
    Batch batch{};std::array<Citizen*,2> parents{};unsigned count=0;
    const auto event=source_tag|child.id;
    for(auto* parent:{&a,&b}){
        if(parent->id<3||!parent->health)continue;
        // In the parenthood-only profile a parent has at most one due
        // gestation per tick. Refuse duplicate callbacks, not a new draw.
        if(live_citizen(w,parent->id)!=parent||
           (parent->personality_tick==w.tick
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            &&(!prior||!prior_context||!prior(prior_context,*parent,w.tick))
#endif
           )){failed=true;return;}
        const Exposure e{parent->id,event,w.tick,parent->personality_sequence+1,
            Experience::parenthood,significance,true,Impact::personal};
        const auto receipt=propose(w,e,event_roll(w.seed,e.pixel_id,event));
        if(!receipt.valid){failed=true;return;}
        batch[count]=receipt;parents[count++]=parent;
    }
    if(!count)return;
    // Reserve all receipts before applying either parent's new traits.
    // Failure aborts the segment before its checkpoint can be published.
    if(!sink||!sink(context,batch,count)){failed=true;return;}
    for(unsigned i=0;i<count;++i){
        auto& parent=*parents[i];const auto& receipt=batch[i];
        parent.personality=receipt.after;
        parent.personality_sequence=receipt.source.sequence;
        parent.personality_tick=w.tick;
    }
}
}
