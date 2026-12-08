#pragma once
#include "annual_family_policy.hpp"
#include "probability.hpp"
#include "founder_policy.hpp"
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
#include "annual_family_window.hpp"
#endif
#ifdef PG_LAB_FAMILY_EVIDENCE
#include "annual_family_evidence.hpp"
#endif

namespace genesis::annual_family {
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
    if(!room()){
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
        capacity_rejections(w);
#endif
        return;
    }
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
        if(!founder_policy::has_reproductive_future(w)){
            std::uint32_t value{};
#ifdef PG_REPRODUCTIVE_DRIVE_PROBE
            const auto faces=reproductive_drive::chance(w.founders[0],w.founders[1]);
            constexpr unsigned total=100;
#else
            constexpr unsigned faces=1,total=4;
#endif
            const bool success=w.streams[reproduction].bounded(total,value)&&
                genesis::probability::succeeds_on<total>(value,std::min(faces,total));
#ifdef PG_LAB_FAMILY_EVIDENCE
            observe_roll({w.tick,year_at(w.tick),1,2,faces,age_fertility::scale,
                          faces,value,total,success,true});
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
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
    attempt_window(w,admit,eligible,room,busy);
#else
    detail::ParentTiles index{};
    const auto year=year_at(w.tick);
    const auto residue=due_residue(w.seed,w.tick);
    bool has_due=false;
    for(std::size_t i=0;i<w.descendant_count;++i){
        const auto& c=w.descendants[i];const auto s=i+2;
        if(busy[s]||!viable(c)||
           !age_fertility::for_citizen(c,w.tick)){
            busy[s]=true;continue;
        }
        index.add(c,s);has_due=has_due||c.id%slots==residue;
    }
    if(!has_due||index.count<2)return;
    index.sort();
    // Each eligible mortal may initiate once per calendar year. A passive
    // partner may be selected on a different date if not already gestating.
    // The existing gestation transaction, not a population quota, limits births.
    for(std::size_t i=0;i<w.descendant_count&&room();++i){
        const auto& c=w.descendants[i];const auto s=i+2;
        if(busy[s]||c.id%slots!=residue)continue;
        const auto other=partner(index,c,s,busy,w.seed,year);
        if(other==live_capacity)continue;
        const auto& b=w.descendants[other-2];
        const auto probability=odds(c,b,w.tick);
        const auto value=roll(w.seed,c.id,year);
        const bool success=genesis::probability::succeeds(value,
            std::min(probability.effective,1000u));
#ifdef PG_LAB_FAMILY_EVIDENCE
        observe_roll({w.tick,year,c.id,b.id,probability.base,probability.fertility,
                      probability.effective,value,1000,success,false});
#endif
        if(!success)continue;
        w.pregnancies[w.pregnancy_count++]={std::min(c.id,b.id),std::max(c.id,b.id),
                                            w.tick+gestation_ticks};
#ifdef PG_REPRODUCTIVE_DRIVE_PROBE
        reproductive_drive::conceived(w.descendants[i]);
        reproductive_drive::conceived(w.descendants[other-2]);
#endif
        busy[s]=busy[other]=true;
    }
#endif
}
}
