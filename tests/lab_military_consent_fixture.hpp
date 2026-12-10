#pragma once
#include "../core/military_recruitment.hpp"
#include <stdexcept>

namespace genesis::lab::military_consent_fixture {
// Controlled read-only recruitment proof. No soldier, food or asset is created.
inline void verify(const World& w) {
    const auto check=[](bool ok,const char* message) {
        if(!ok)throw std::runtime_error(message);
    };
    // D05: configured D100 consent is separate from authority, innate
    // inclination, and the conserved equipment/service commit. This probe
    // cannot enlist or consume a shared simulation RNG stream.
    genesis::Citizen volunteer{};
    volunteer.id=3;
    volunteer.birth_tick=1;
    volunteer.health=100;
    volunteer.combat_inclination=75;
#ifdef PG_INHERITED_STRENGTH_PROBE
    volunteer.strength=80;
#endif
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    volunteer.initial_age_years=18;
#endif
    const genesis::polity::AuthorityTerm nomination{7,2,1,1};
    const auto consent_streams_before=w.streams;
    using genesis::military::recruitment::Policy;
    const auto consent=genesis::military::recruitment::decide(
        w,volunteer,nomination,Policy{true,30});
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    check(consent.assessed&&consent.pixel==volunteer.id&&consent.organization==7&&
          consent.term_since==1&&consent.tick==w.tick&&
          consent.face>=1&&consent.face<=100&&
          consent.acceptance_faces==30&&consent.inclination==75,
          "configured voluntary D100 receipt missing or malformed");
    check(consent.accepted==(consent.face<=30),
          "individual consent does not match its recorded D100 threshold");
    const auto repeated=genesis::military::recruitment::decide(
        w,volunteer,nomination,Policy{true,30});
    check(repeated.face==consent.face&&repeated.accepted==consent.accepted,
          "same candidate and term can reroll a voluntary refusal");
    check(!genesis::military::recruitment::decide(
          w,volunteer,nomination,Policy{true,0}).accepted,
          "zero approved consent faces admitted a candidate");
    const auto all_faces=genesis::military::recruitment::decide(
        w,volunteer,nomination,Policy{true,100});
    check(all_faces.assessed&&all_faces.accepted&&
          genesis::military::recruitment::valid(all_faces),
          "D100 boundary rejected a full-face fixture");
    check(all_faces.chair==nomination.chair&&
          all_faces.term_formed==nomination.formed,
          "consent receipt did not retain its full authority term");
    auto corrupted=all_faces;
    corrupted.face=0;
    check(!genesis::military::recruitment::valid(corrupted)&&
          !genesis::military::recruitment::preferred(corrupted, {}),
          "an impossible D100 face was accepted or ranked");
    corrupted=all_faces;
    corrupted.accepted=false;
    check(!genesis::military::recruitment::valid(corrupted),
          "the acceptance verdict disagreed with its D100 receipt");
    corrupted=all_faces;
    corrupted.effective_strength=101;
    check(!genesis::military::recruitment::valid(corrupted),
          "out-of-range combat strength was ranked");
    corrupted=all_faces;
    corrupted.term_formed=corrupted.term_since+1;
    check(!genesis::military::recruitment::valid(corrupted),
          "consent admitted a future council formation");
    corrupted=all_faces;
    corrupted.chair=0;
    check(!genesis::military::recruitment::valid(corrupted),
          "consent without a real chair was admitted");
    auto strong=all_faces;
    strong.pixel=10;strong.effective_strength=80;strong.inclination=30;
    auto weaker=strong;
    weaker.pixel=11;weaker.effective_strength=70;weaker.inclination=100;
    check(genesis::military::recruitment::preferred(strong,weaker)&&
          !genesis::military::recruitment::preferred(weaker,strong),
          "recruitment strength precedence did not select qualified strength");
    weaker.effective_strength=80;weaker.inclination=20;
    check(genesis::military::recruitment::preferred(strong,weaker),
          "recruitment inclination did not resolve equal strength");
    weaker.inclination=30;
    check(genesis::military::recruitment::preferred(strong,weaker)&&
          !genesis::military::recruitment::preferred(strong,strong),
          "recruitment identity tie or duplicate became ambiguous");
    weaker.organization=8;
    check(!genesis::military::recruitment::preferred(strong,weaker),
          "recruitment compared candidates from different councils");
    weaker=strong;weaker.pixel=11;weaker.chair=3;
    check(!genesis::military::recruitment::preferred(strong,weaker),
          "recruitment compared candidates under different chair authority");
    weaker=strong;weaker.pixel=11;weaker.term_formed=0;
    check(!genesis::military::recruitment::preferred(strong,weaker),
          "recruitment compared candidates with invalid council identity");
#endif
    check(!genesis::military::recruitment::decide(
          w,volunteer,nomination,Policy{}).assessed,
          "unconfigured recruitment policy granted consent");
    check(!genesis::military::recruitment::decide(
          w,volunteer,nomination,Policy{true,101}).assessed,
          "out-of-range consent probability was accepted");
    for(unsigned stream=0;stream<w.streams.size();++stream)
        check(w.streams[stream].state==consent_streams_before[stream].state,
              "D100 consent consumed an existing world RNG stream");
    volunteer.combat_inclination=101;
    check(!genesis::military::recruitment::decide(
          w,volunteer,nomination,Policy{true,30}).assessed,
          "invalid inherited military inclination was admitted");
    volunteer.combat_inclination=75;
    volunteer.health=0;
    check(!genesis::military::recruitment::decide(
          w,volunteer,nomination,Policy{true,30}).assessed,
          "dead candidate received voluntary recruitment chance");
    volunteer.health=100;
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    // The component fixture's world is already in year 20: a simulated
    // 17-year-old must have arrived this tick, not at founding.
    volunteer.birth_tick=w.tick;
    volunteer.initial_age_years=17;
    check(!genesis::military::recruitment::decide(
          w,volunteer,nomination,Policy{true,30}).assessed,
          "underage candidate received military consent roll");
#endif
    check(volunteer.military_service.status==genesis::military::service::Status::never,
          "read-only consent created an unqualified soldier");
}
}
