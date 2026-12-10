#pragma once
// Controlled role-lifecycle regression. No production, inventory or
// enlistment is committed by this fixture; the actual council and rations
// are supplied by the full economy test at its real authorization boundary.
#include "../core/military_labor.hpp"
#include <stdexcept>

namespace genesis::lab::military_occupation_cases {
template<class Prepare>
inline void verify(World& w,Citizen& applicant,const Prepare& prepare) {
    const auto check=[](bool ok,const char* why) {
        if(!ok)throw std::runtime_error(why);
    };
    check(w.tick>1&&!applicant.career_time.occupation&&
          prepare().pixel==applicant.id,
          "controlled volunteer must already pass real council/ration gates");
    const auto former=applicant.career_time;
    const auto role=unsigned(career::registry::Role::material_processor);
    // Model a separately completed past paid shift using the existing
    // career ledger owner. The test creates no new physical material.
    check(career::work_time::credit(applicant.career_time,role,w.tick-1)&&
          valid_career_time(applicant,w.tick)&&
          applicant.career_time.occupation==role&&
          applicant.career_time.last_tick<w.tick,
          "past primary employment fixture is not a valid career book");
    check(!prepare().pixel,
          "idle active civilian profession was duplicated into military labor");
    // Only the incumbent career owner may release its primary assignment;
    // prior work ticks/skills persist and may not be refunded.
    check(career::work_time::displace_on_closure(
              applicant.career_time,role,career::Opportunity::permanently_closed)&&
          !applicant.career_time.occupation&&
          applicant.career_time.ticks[career::work_time::index(role)]==1&&
          valid_career_time(applicant,w.tick)&&
          prepare().pixel==applicant.id,
          "legitimate civilian-role release did not reopen voluntary eligibility");
    applicant.career_time=former;
    check(valid_career_time(applicant,w.tick)&&prepare().pixel==applicant.id,
          "occupation preflight altered the resident or actual council state");
}
} // namespace genesis::lab::military_occupation_cases
