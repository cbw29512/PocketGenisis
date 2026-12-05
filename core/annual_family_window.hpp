#pragma once
#include "annual_family_policy.hpp"
#ifdef PG_LAB_FAMILY_EVIDENCE
#include "annual_family_evidence.hpp"
#endif

namespace genesis::annual_family {
using Rejection=family_rules::Rejection;
inline void reject(const World& w,const Citizen& c,Rejection reason) noexcept {
#ifdef PG_LAB_FAMILY_EVIDENCE
    observe_rejection({w.tick,year_at(w.tick),c.id,reason});
#else
    (void)w;(void)c;(void)reason;
#endif
}
inline void capacity_rejections(const World& w) noexcept {
    for(std::size_t i=0;i<w.descendant_count;++i){
        const auto& c=w.descendants[i];
        if(window_open(w.seed,c,w.tick)&&life_stage(c,w.tick)==LifeStage::adult)
            reject(w,c,Rejection::capacity);
    }
}
template<class Admission,class Eligible,class Room>
inline void attempt_window(World& w,const Admission& admit,const Eligible& eligible,
        const Room& room,std::array<bool,live_capacity>& busy) noexcept {
    detail::ParentTiles index{};
    std::array<Rejection,live_capacity> reasons{};
    const auto year=year_at(w.tick);
    bool has_due=false;
    for(std::size_t i=0;i<w.descendant_count;++i){
        const auto& c=w.descendants[i];
        has_due=has_due||window_open(w.seed,c,w.tick);
    }
    if(!has_due)return;
    for(std::size_t i=0;i<w.descendant_count;++i){
        const auto& c=w.descendants[i];const auto s=i+2;
        auto reason=(busy[s]||draw_used(c,year))?Rejection::busy:family_rules::eligibility(w,c);
        if(reason==Rejection::none&&(!admit(c)||!eligible(c,w.tick)))
            reason=Rejection::admission;
        if(reason==Rejection::none&&!age_fertility::for_parent(c.id,c.birth_tick,w.tick,ticks_per_year))
            reason=Rejection::age;
        reasons[s]=reason;
        if(reason!=Rejection::none)busy[s]=true;
        else index.add(c,s);
    }
    index.sort();
    for(std::size_t i=0;i<w.descendant_count;++i){
        auto& c=w.descendants[i];const auto s=i+2;
        if(!window_open(w.seed,c,w.tick))continue;
        // Pre-adult/elder checks are not reproductive opportunities. Report
        // their exclusion once, at the beginning of their nominal window.
        if(reasons[s]==Rejection::age){
            const auto pulse=unsigned((w.tick-1)%ticks_per_year/interval)+1;
            if(pulse==window_start(w.seed,c.id,year))reject(w,c,Rejection::age);
            continue;
        }
        if(reasons[s]!=Rejection::none){reject(w,c,reasons[s]);continue;}
        if(busy[s]){reject(w,c,Rejection::busy);continue;}
        if(!room()){reject(w,c,Rejection::capacity);continue;}
        const auto other=partner(index,c,s,busy,w.seed,year,&w);
        if(other==live_capacity){reject(w,c,Rejection::no_partner);continue;}
        auto& b=w.descendants[other-2];
        const auto probability=odds(c,b,w.tick);
        const auto value=roll(w.seed,c.id,year);
        const bool success=value<probability.effective;
        // Consume the initiation even on a failed die. Save this stamp before
        // any subsequent opportunity; restart cannot grant another draw.
        // The actual draw consumes the annual initiation for both participants,
        // whether it succeeds or fails. Rejected eligibility checks do not.
        c.last_reproductive_draw_tick=w.tick;
        b.last_reproductive_draw_tick=w.tick;
#ifdef PG_LAB_FAMILY_EVIDENCE
        observe_roll({w.tick,year,c.id,b.id,probability.base,probability.fertility,
                      probability.effective,value,family_rules::dice_faces,success,false,
                      probability.health_bps,probability.nutrition_odds_bps,probability.motivation_bps});
#endif
        if(!success)continue;
        w.pregnancies[w.pregnancy_count++]={std::min(c.id,b.id),std::max(c.id,b.id),
                                            w.tick+gestation_ticks};
#ifdef PG_REPRODUCTIVE_DRIVE_PROBE
        reproductive_drive::conceived(c);reproductive_drive::conceived(b);
#endif
        busy[s]=busy[other]=true;
    }
}
}
