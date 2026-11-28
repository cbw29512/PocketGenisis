#pragma once
#include "world.hpp"
#include <algorithm>
namespace genesis::relationships {
// Candidate state: keyed by immutable citizen IDs, not compacted slots.
// Persistence and global partner selection are separate release gates.
enum class Stage : std::uint8_t { acquaintance, friends, in_love, partners, separated, bereaved };
enum class Event : std::uint8_t { none, friendship, mutual_love, partnership, separation, reconciliation, bereavement, anniversary };
inline constexpr std::uint64_t pulse=600;
struct Bond {
    std::uint64_t a{},b{},last_tick{},first_met{},first_love{},first_partnership{},together_since{},golden_anniversary{},lost_at{};
    std::uint8_t affection_a{},affection_b{},trust{};
    Stage stage{};
};
struct Interaction {
    // Caller verifies actual contact, and evidence of help or disagreement.
    bool contact{},kindness{},disagreement{},available_a{},available_b{},romance_allowed{};
    unsigned roll_a{},roll_b{}; // Independent draws in [0,99].
};
struct Result { bool accepted{};Event event{}; };
inline unsigned compatibility(const Citizen& a,const Citizen& b) noexcept {
    unsigned diff=0;
    for(unsigned i=0;i<a.personality.size();++i){
        const auto x=a.personality[i],y=b.personality[i];diff+=x>y?x-y:y-x;
    }
    return 100-std::min(100u,diff/unsigned(a.personality.size()));
}
inline bool adult(const Citizen& c,std::uint64_t tick) noexcept {
    return c.id&&c.health&&c.birth_tick<=tick&&life_stage(c,tick)>=LifeStage::adult;
}
inline bool valid(const Bond& b) noexcept {
    return b.a&&b.a<b.b&&b.affection_a<=100&&b.affection_b<=100&&b.trust<=100&&
        unsigned(b.stage)<=unsigned(Stage::bereaved)&&b.first_met<=b.last_tick&&b.first_love<=b.last_tick&&
        (!b.first_love||(b.first_met&&b.first_met<=b.first_love))&&
        (b.stage==Stage::acquaintance||b.first_met)&&
        b.first_partnership<=b.last_tick&&b.together_since<=b.last_tick&&
        b.golden_anniversary<=b.last_tick&&b.lost_at<=b.last_tick&&
        (!b.first_partnership||(b.first_love&&b.first_love<=b.first_partnership))&&
        (!b.together_since||(b.first_partnership&&b.first_partnership<=b.together_since))&&
        (!b.golden_anniversary||(b.first_partnership&&b.golden_anniversary>=b.first_partnership&&
          b.golden_anniversary-b.first_partnership>=50*ticks_per_year))&&
        ((b.stage==Stage::partners)==bool(b.together_since))&&
        ((b.stage==Stage::bereaved)==bool(b.lost_at))&&
        (b.stage!=Stage::in_love||b.first_love)&&
        (b.stage!=Stage::separated||b.first_love);
}
inline std::uint8_t adjusted(unsigned value,int delta) noexcept {
    return static_cast<std::uint8_t>(std::clamp(int(value)+delta,0,100));
}
// One interaction per simulated pulse at most; no rendering/time-speed input.
// Coefficients are provisional design parameters, not empirical human rates.
inline Result advance(Bond& b,const Citizen& a,const Citizen& c,std::uint64_t tick,Interaction i) noexcept {
    if(!valid(b)||a.id!=b.a||c.id!=b.b||tick<=b.last_tick||tick-b.last_tick<pulse||
       !adult(a,tick)||!adult(c,tick)||i.roll_a>=100||i.roll_b>=100||
       (i.kindness&&i.disagreement)||((i.kindness||i.disagreement)&&!i.contact)||
       b.stage==Stage::bereaved)return {};
    b.last_tick=tick;
    if(!i.contact){
        if(b.stage==Stage::partners&&!b.golden_anniversary&&tick-b.together_since>=50*ticks_per_year){
            b.golden_anniversary=tick;return {true,Event::anniversary};
        }
        return {true,Event::none};
    }
    if(!b.first_met)b.first_met=tick;
    const auto fit=compatibility(a,c);
    const unsigned chance_a=std::min(95u,20u+fit/2+a.personality[2]/4u);
    const unsigned chance_b=std::min(95u,20u+fit/2+c.personality[2]/4u);
    const bool yes_a=i.roll_a<chance_a,yes_b=i.roll_b<chance_b;
    const int bonus=i.kindness?3:0;
    b.affection_a=adjusted(b.affection_a,i.disagreement?-8:yes_a?2+bonus:0);
    b.affection_b=adjusted(b.affection_b,i.disagreement?-8:yes_b?2+bonus:0);
    b.trust=adjusted(b.trust,i.disagreement?-10:yes_a&&yes_b?2+bonus:0);
    const auto mutual=std::min(b.affection_a,b.affection_b);
    if((b.stage==Stage::partners||b.stage==Stage::in_love)&&(mutual<25||b.trust<20)){
        b.stage=Stage::separated;b.together_since=0;return {true,Event::separation};
    }
    if(b.stage==Stage::acquaintance&&mutual>=20&&b.trust>=20){
        b.stage=Stage::friends;return {true,Event::friendship};
    }
    // Mutual willingness and verified availability are necessary; even
    // perfect compatibility or reproductive drive cannot force romance.
    const bool willing=i.romance_allowed&&i.available_a&&i.available_b&&yes_a&&yes_b&&!i.disagreement;
    if((b.stage==Stage::friends||b.stage==Stage::separated)&&willing&&mutual>=65&&b.trust>=60){
        const bool first=!b.first_love;b.stage=Stage::in_love;
        if(first)b.first_love=tick;
        return {true,first?Event::mutual_love:Event::reconciliation};
    }
    if(b.stage==Stage::in_love&&willing&&mutual>=85&&b.trust>=80){
        b.stage=Stage::partners;b.together_since=tick;
        if(!b.first_partnership)b.first_partnership=tick;
        return {true,Event::partnership};
    }
    if(b.stage==Stage::partners&&!b.golden_anniversary&&tick-b.together_since>=50*ticks_per_year){
        b.golden_anniversary=tick;return {true,Event::anniversary};
    }
    return {true,Event::none};
}
// Caller supplies authoritative death record; never infer death from absence.
inline Result bereave(Bond& b,const DeathRecord& death) noexcept {
    if(!valid(b)||b.stage==Stage::bereaved||death.death_tick<b.last_tick||!death.death_tick||death.citizen.id<3||
       (death.citizen.id!=b.a&&death.citizen.id!=b.b)||
       (b.stage!=Stage::partners&&b.stage!=Stage::in_love))return {};
    b.last_tick=death.death_tick;b.lost_at=death.death_tick;b.together_since=0;
    b.stage=Stage::bereaved;return {true,Event::bereavement};
}
}
