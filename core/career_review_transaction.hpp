#pragma once
#include "career_employment_lifecycle.hpp"

namespace genesis::career::employment {
// The owner persists this receipt alongside the state and staffing transaction.
// A review that retains the old job is evidence too, not an implicit change.
struct ReviewReceipt {
    Entry entry{};
    Decision decision{};
    unsigned choice_roll{selection::no_roll};
    // Actual discretionary review preference and effective annual threshold.
    // Forced displacement and retirement are distinct decisions.
    unsigned reconsider_factor{},reconsider_bps{};
};
enum class ReviewResult : std::uint8_t { rejected, unchanged, committed };

template<std::size_t N,class Reserve>
inline ReviewResult review_employed(std::array<Slot,N>& slots,State& state,
        std::uint64_t seed,std::uint64_t pixel,std::uint64_t tick,
        std::uint64_t arrival,unsigned initial_age,std::uint64_t year,bool alive,
        bool can_seek,const std::array<selection::Option,N>& abilities,
        const personality_policy::Traits& traits,Context context,
        Reserve&& reserve) noexcept {
    static_assert(noexcept(reserve(ReviewReceipt{})),"reservation must be noexcept");
    if(pixel<3||!alive||!year||tick<arrival||tick<state.entered_tick||
       !valid(state)||!valid(slots)||state.status!=Status::employed||
       !personality_policy::valid(traits)||
       (initial_age<18&&(tick-arrival)/year<18-initial_age))
        return ReviewResult::rejected;
    const auto source=index(slots,state.role_id);
    if(source==N||!slots[source].demand.staffed)return ReviewResult::rejected;
    for(std::size_t i=0;i<N;++i)
        if(abilities[i].role_id!=slots[i].role_id||abilities[i].aptitude>100||
           unsigned(abilities[i].intent)>=unsigned(personality_policy::Intent::count))
            return ReviewResult::rejected;

    // Bounded scratch state: no partial commitment when evidence cannot be reserved.
    auto next=state;auto staffing=slots;
    const auto local=[](Entry) noexcept {return true;};
    Decision decision=Decision::none;
    unsigned roll=selection::no_roll,reconsider_factor=0,reconsider_bps=0;
    if(!role_survives(slots[source])){
        // Confirmed closure can displace a worker outside a birthday.
        if(!leave(staffing,next,pixel,tick,ExitReason::displacement,true,false,local))
            return ReviewResult::rejected;
        decision=Decision::seek_work;
    }else{
        // Derive market conditions from the actual owner-supplied slots.
        // Temporary outages preserve the current occupation and block transfers.
        context.current=slots[source].demand;context.current_available=true;
        context.retired=false;context.alternative_available=false;context.alternative={};
        const auto offer=options(slots,abilities,state);
        unsigned best=0;
        for(std::size_t i=0;i<N;++i){
            const auto& o=offer[i];
            if(!can_seek||!open_for_entry(slots[source])||!o.available||!o.qualified||
               o.demand.staffed>=o.demand.required)continue;
            const auto pressure=fraction_bps(o.demand.required-o.demand.staffed,o.demand.required);
            if(!context.alternative_available||pressure>best){
                best=pressure;context.alternative=o.demand;context.alternative_available=true;
            }
        }
        if(!career::valid(context))return ReviewResult::rejected;
        reconsider_factor=personality_policy::factor(personality_policy::Intent::change_career,traits);
        reconsider_bps=personalized_consideration_bps(context,reconsider_factor);
        decision=review_with_origin(seed,pixel,arrival,initial_age,tick,year,next.review,context,55,reconsider_factor);
        if(decision==Decision::none)return ReviewResult::unchanged;
        if(decision==Decision::enter_workforce)decision=Decision::retain;
        if(decision==Decision::retire){
            if(!leave(staffing,next,pixel,tick,ExitReason::retirement,true,true,local))
                return ReviewResult::rejected;
        }else if(decision==Decision::reconsider&&context.alternative_available&&
                 slots[source].demand.staffed>slots[source].demand.required){
            const auto a=selection::assess(offer,traits,true,can_seek);
            unsigned count=0;for(auto n:a.distribution.count)count+=n!=0;
            if(!a.distribution.valid||!count)return ReviewResult::rejected;
            if(count>1){
                // Separate stable per-Pixel biological-age domain, no shared RNG.
                Rng root{seed^UINT64_C(0x4341524545524348)};
                Rng individual{root.next()^pixel};
                Rng annual{individual.next()^next.review.last_age};
                std::uint32_t face{};
                if(!annual.bounded(selection::no_roll,face))return ReviewResult::rejected;
                roll=face;
            }
            if(!admit(staffing,next,pixel,tick,arrival,initial_age,year,true,can_seek,
                      abilities,traits,roll,local))return ReviewResult::rejected;
        }
    }
    if(!reserve(ReviewReceipt{{pixel,tick,state,next},decision,roll,reconsider_factor,reconsider_bps}))
        return ReviewResult::rejected;
    slots=staffing;state=next;
    return ReviewResult::committed;
}
}
