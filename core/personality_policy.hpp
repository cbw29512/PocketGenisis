#pragma once
#include "decision_probability.hpp"

namespace genesis::personality_policy {
// Canonical Citizen/CSV trait order. No additional saved fields.
enum Trait : std::size_t { curiosity,diligence,compassion,creativity,sociability,risk_tolerance,trait_count };
using Traits=std::array<std::uint8_t,trait_count>;
// Preferences, not new jobs, skills, resources or execution mechanics.
enum class Intent : std::uint8_t {
    rest,meet_need,care,cooperate,trade,form_relationship,seek_family,
    learn,teach,research,practice,work,maintain,explore,migrate,
    retreat,observe,investigate,hunt,tame,conserve,negotiate,confront,
    change_career,retain_career,count
};
inline constexpr unsigned version=1;
inline bool valid(const Traits& p) noexcept {
    for(auto trait:p)if(trait>100)return false;
    return true;
}
inline unsigned affinity(Intent intent,const Traits& p) noexcept {
    if(!valid(p))return 101;
    const auto mean=[](unsigned a,unsigned b) noexcept{return (a+b)/2;};
    switch(intent){
    // Biological needs and neutral observation do not get trait bonuses.
    case Intent::rest:case Intent::meet_need:case Intent::observe:return 50;
    case Intent::care:return p[compassion];
    case Intent::cooperate:case Intent::negotiate:return mean(p[compassion],p[sociability]);
    case Intent::trade:case Intent::form_relationship:return p[sociability];
    // Preserve the existing fictional family-attention assumption only;
    // it is not a claim that a personality predicts biological fertility.
    case Intent::seek_family:return mean(p[compassion],p[sociability]);
    case Intent::learn:case Intent::investigate:return p[curiosity];
    case Intent::teach:return mean(p[compassion],p[diligence]);
    case Intent::research:return (unsigned(p[curiosity])+p[creativity]+p[diligence])/3;
    case Intent::practice:case Intent::work:case Intent::maintain:
    case Intent::retain_career:return p[diligence];
    case Intent::explore:case Intent::migrate:return mean(p[curiosity],p[risk_tolerance]);
    case Intent::retreat:return 100u-p[risk_tolerance];
    case Intent::hunt:return p[risk_tolerance];
    // Risk tolerance is not aggression. Leave confrontation neutral until
    // an actual conflict policy, context and evidence justify a binding.
    case Intent::confront:return 50;
    case Intent::tame:return p[compassion];
    case Intent::conserve:return mean(p[diligence],p[compassion]);
    case Intent::change_career:return mean(p[curiosity],p[creativity]);
    default:return 101;
    }
}
inline unsigned factor(Intent intent,const Traits& p) noexcept {
    return decision_probability::trait_factor(affinity(intent,p));
}
enum class Baseline : std::uint8_t { trait_free, already_weighted };
template<std::size_t N>
inline decision_probability::ChoiceWeights<N> inputs(
        const std::array<Intent,N>& intents,const std::array<unsigned,N>& base,
        const std::array<bool,N>& eligible,const Traits& p,Baseline origin) noexcept {
    decision_probability::ChoiceWeights<N> out{};
    if(!valid(p)||unsigned(origin)>unsigned(Baseline::already_weighted))return out;
    out.baseline=base;out.eligible=eligible;
    for(std::size_t i=0;i<N;++i){
        if(unsigned(intents[i])>=unsigned(Intent::count))return {};
        // Existing utility weights already contain traits; never multiply twice.
        out.factor[i]=origin==Baseline::already_weighted?100u:factor(intents[i],p);
    }
    return out;
}
}
