#pragma once
#include "annual_family_policy.hpp"

namespace genesis::annual_family {
// The survival action owns movement. No extra tick, teleport, or forced
// pairing is introduced by the conception decision itself.
inline bool gestating(const World& w,std::uint64_t id) noexcept {
    for(std::size_t i=0;i<w.pregnancy_count;++i){
        const auto& p=w.pregnancies[i];
        if(p.parent1==id||p.parent2==id)return true;
    }
    return false;
}
inline bool seek_partner(World& w,Citizen& c) noexcept {
    // The lifecycle evaluates after survival advances the clock. Use that
    // upcoming pulse; other ticks do not spend CPU on partner searches.
    if(w.tick==UINT64_MAX||!window_open(w.seed,c,w.tick+1)||
       family_rules::eligibility(w,c)!=family_rules::Rejection::none||
       gestating(w,c.id))return false;
    const Citizen* target=nullptr;
    const int radius=std::min(family_rules::search_radius,awareness_radius(c,w.tick));
    int best=radius+1;
    for(std::size_t i=0;i<w.descendant_count;++i){
        const auto& other=w.descendants[i];
        if(other.id==c.id)continue;
        const auto distance=std::abs(int(c.x)-int(other.x))+std::abs(int(c.y)-int(other.y));
        if(distance>=best||distance>radius||
           family_rules::eligibility(w,other)!=family_rules::Rejection::none||
           gestating(w,other.id)||draw_used(other,year_at(w.tick+1))||
           !family_rules::reachable(w,c,other,radius))continue;
        target=&other;best=distance;
        if(best<=family_rules::meeting_radius&&
           family_rules::reachable(w,c,other,family_rules::meeting_radius))return true;
    }
    return target&&move_toward(w,c,target->x,target->y);
}
}
