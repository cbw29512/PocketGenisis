#include "../tools/lab_full_statistics.hpp"
#include "../core/military_labor.hpp"
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>

static void check(bool ok,const char* why) {
    if(!ok) throw std::runtime_error(why);
}

int main() {
    try {
#ifndef PG_ANNUAL_SENESCENCE_PROBE
#error "full engine keeps annual senescence"
#endif
#ifdef PG_NATURAL_BALANCE_LAB_PROBE
#error "natural balance mortality conflicts with annual senescence"
#endif
#ifdef PG_WINTER_FORAGE_PROBE
#error "winter human forage stays off; lush browse is the winter supply"
#endif
#ifndef PG_LUSH_FOUNDING_PROBE
#error "full engine keeps lush rooted browse"
#endif
#ifdef PG_WILDLIFE_PREY_SWITCH_PROBE
#error "prey switch stays off; encounter::hunt is the routed predator path"
#endif
#ifndef PG_WILDLIFE_ENCOUNTER_PROBE
#error "full engine keeps wildlife encounters"
#endif
#ifdef PG_ADVANCED_GEOLOGY_LAB_PROBE
#error "advanced geology is not called from world_step"
#endif
#ifndef PG_D1000_RESEARCH_PROBE
#error "full engine keeps annual research"
#endif
#ifndef PG_LAB_PRIMITIVE_MORTALITY
#error "full engine must select the qualified primitive mortality baseline"
#endif
        static_assert(genesis::descendant_capacity==4096,"lab profile uses the disposable 4096 living cap");
        static_assert(genesis::history_capacity==8192,"lab profile uses the disposable 8192 history cap");
        static_assert(genesis::history_capacity<0x8000,"history index high bit stays reserved");

        // A shelter's active caretaker is a primary civilian obligation.
        // Reject unsafe enlistment without inventing a replacement worker.
        genesis::infrastructure::Responsibilities shelter_roles{};
        check(!genesis::military::labor::shelter_release_ready(shelter_roles,2),
              "founder must not be recruited");
        check(genesis::military::labor::shelter_release_ready(shelter_roles,3),
              "unassigned mortal should not be falsely blocked");
        shelter_roles[0].manager=3;
        check(!genesis::military::labor::shelter_release_ready(shelter_roles,3),
              "enlistment abandoned a shelter caretaker position");
        check(genesis::military::labor::shelter_release_ready(shelter_roles,4),
              "another resident's shelter responsibility blocked recruitment");
        shelter_roles[0].manager=0;
        check(genesis::military::labor::shelter_release_ready(shelter_roles,3),
              "a released shelter responsibility kept a false recruitment lock");

        genesis::AdmissionHeadroom active{};
        active.valid=true;
        active.history_remaining=4;
        check(std::string(genesis::lab::full_engine::capacity_limit(active))=="active",
              "active cap must be named");
        genesis::AdmissionHeadroom history{};
        history.valid=true;
        history.active_remaining=4;
        check(std::string(genesis::lab::full_engine::capacity_limit(history))=="history",
              "history cap must be named");
        genesis::AdmissionHeadroom both{};
        both.valid=true;
        check(std::string(genesis::lab::full_engine::capacity_limit(both))=="active+history",
              "both caps must be named");
        genesis::AdmissionHeadroom open{};
        open.valid=true;
        open.active_remaining=1;
        open.history_remaining=1;
        check(std::string(genesis::lab::full_engine::capacity_limit(open)).empty(),
              "open capacity is not a stop");

        auto sim=std::make_unique<genesis::integrated::Simulation>();
        check(sim->create(1),"founding rejected");
        const auto cadence=genesis::lab::full_engine::default_cadence;
        for(int i=0;i<600;++i) {
            const auto before=sim->state().world.tick;
            check(genesis::world_step::step(*sim,cadence),"world_step rejected");
            check(sim->state().world.tick==before+1,"clock did not advance once");
        }
        check(genesis::integrated::valid(sim->state()),"state invariant failed");
        const auto row=genesis::lab::full_engine::capture(
            sim->state(),1,0,sim->state().world.descendant_count+2,cadence,"year");
        // A current-year community contributor total must reach both the
        // year summary and the per-technology research ledger.
        auto contributor_sample=std::make_unique<genesis::integrated::State>(sim->state());
        auto& community=contributor_sample->knowledge.communities[0];
        community.id=1;
        community.contributors_year=contributor_sample->world.tick/
            genesis::discovery::normal_cadence+1;
        community.contributors=3;
        contributor_sample->knowledge.community_count=1;
        auto& annual_fire=community.annual[genesis::discovery::fire];
        annual_fire.checked=true;
        annual_fire.attempts=1;
        annual_fire.failures=1;
        annual_fire.configured_ppm=700000;
        annual_fire.effective_ppm=707000;
        const auto contributor_row=genesis::lab::full_engine::capture(
            *contributor_sample,1,0,contributor_sample->world.descendant_count+2,cadence,"year");
        check(contributor_row.research_contributors==3,
              "current-year community contributors missing from the year summary");
        std::ostringstream contributor_rows;
        genesis::lab::full_engine::write_research_rows(contributor_rows,*contributor_sample,0);
        check(contributor_rows.str().find(",1,3\n")!=std::string::npos,
              "community contributor total missing from per-technology research output");
        const auto& w=sim->state().world;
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
        check(all_faces.assessed&&all_faces.accepted,
              "D100 boundary rejected a full-face fixture");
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
        volunteer.initial_age_years=17;
        check(!genesis::military::recruitment::decide(
              w,volunteer,nomination,Policy{true,30}).assessed,
              "underage candidate received military consent roll");
#endif
        check(volunteer.military_service.status==genesis::military::service::Status::never,
              "read-only consent created an unqualified soldier");
        const auto& knowledge=sim->state().knowledge;
        check(row.accepted_seed==w.seed,"accepted seed drifted");
        check(row.births==w.next_citizen_id-3,"births are not identities issued");
        check(row.deaths==w.archive_count,"deaths are not the archive");
        check(row.living==w.descendant_count+2,"living count drifted");
        check(row.infants+row.children+row.adolescents+row.adults+row.elders==w.descendant_count,
              "stage counts omit or invent mortals");
        check(row.research_attempts==knowledge.attempts,"research attempts drifted");
        check(row.research_successes==knowledge.successes,"research successes drifted");
        check(row.research_failures==knowledge.failures,"research failures drifted");
        check(knowledge.attempts==knowledge.successes+knowledge.failures+knowledge.abandoned+
              genesis::discovery::active_experiments(knowledge),"research job accounting broke");
        check(row.research_active==genesis::discovery::active_experiments(knowledge),"active research job was dropped");
        check(row.research_attempts==row.research_successes+row.research_failures+
              row.research_abandoned+row.research_active,"year row drops a research outcome");
        check(row.annual_attempts==row.annual_failures+row.annual_advances,
              "annual outcomes do not match attempts");
        check(row.rules_id==genesis::world_step::persistable_rules_id,"rules id drifted");
        check((row.mechanic_bits&(std::uint64_t{1}<<10))!=0,
              "primitive mortality rule identity missing");
        check(row.food+row.water+row.wood+row.stone>0,"founding stocks missing");
        check(row.first_discoveries==row.discoveries,"first discoveries are the existing discovery count");
        check(row.research_labor_completed==(row.research_successes+row.research_failures)*genesis::discovery::work_required,
              "completed research labor is not finished work");
        check(row.upgrades==genesis::discovery::retained_upgrades(sim->state().knowledge),
              "upgrades drifted from retained levels");
        const auto streams=sim->state().world.streams;
        std::ostringstream research_out;
        genesis::lab::full_engine::write_research_rows(research_out,sim->state(),0);
        check(research_out.str().empty(),"founding has no community research to record");
        std::ostringstream research_header;
        genesis::lab::full_engine::write_research_header(research_header);
        check(research_header.str().find("configured_ppm")!=std::string::npos&&
              research_header.str().find("effective_ppm")!=std::string::npos&&
              research_header.str().find("contributors")!=std::string::npos,
              "research exposure or contributor columns were not recorded");
        std::ostringstream gaps;
        genesis::lab::full_engine::write_accounting_gaps(gaps);
        const auto gap_text=gaps.str();
        for(const char* row:{"benefit_fire,","benefit_stone_tools,","benefit_shelter,",
                             "benefit_cooking,","benefit_food_storage,","benefit_farming,",
                             "benefit_irrigation,","benefit_husbandry,","benefit_soil_amendment,",
                             "benefit_heat_drying,"})
            check(gap_text.find(row)!=std::string::npos,"approved benefit gap was dropped");
        check(gap_text.find("no technology-to-mechanic mapping")==std::string::npos,
              "the approved mappings are defined; the targets are not stochastic");
        for(unsigned i=0;i<streams.size();++i)
            check(sim->state().world.streams[i].state==streams[i].state,
                  "statistics consumed the simulation RNG");
        check(row.admission_attempts==sim->state().founding.attempts,"admission attempts were not recorded");
        check(row.requested_seed==1&&row.accepted_seed==sim->state().world.seed,
              "year row hides the accepted seed");
        std::ostringstream csv;
        genesis::lab::full_engine::write_csv_header(csv);
        genesis::lab::full_engine::write_csv_row(csv,row);
        std::ostringstream json;
        genesis::lab::full_engine::write_json_row(json,row);
        check(csv.str().find("elapsed_ms")==std::string::npos&&
              json.str().find("elapsed_ms")==std::string::npos,
              "wall-clock time leaked into the deterministic record");
        check(csv.str().find("admission_attempts")!=std::string::npos,
              "admission attempts missing from the year record");
        check(csv.str().find("research_contributors")!=std::string::npos&&
              json.str().find("\"research_contributors\":")!=std::string::npos,
              "annual research contributor totals missing from statistics");
        const auto digest=genesis::lab::full_engine::world_digest(sim->state());
        check(digest!=0,"complete persistent-state digest rejected a valid simulation");
        {
            auto again=std::make_unique<genesis::integrated::Simulation>();
            check(again->create(1),"replay founding rejected");
            for(int i=0;i<600;++i)
                check(genesis::world_step::step(*again,cadence),"replay step rejected");
            check(genesis::lab::full_engine::world_digest(again->state())==digest,
                  "same requested seed diverged");
        }
        namespace minerals=genesis::terrain_resources;
        const auto gold=unsigned(minerals::Mineral::gold);
        const auto silver=unsigned(minerals::Mineral::silver);
        {
            auto rejected=std::make_unique<genesis::integrated::Simulation>();
            check(!rejected->create(1,1),"seed 1 met every founding minimum");
            const auto& founding=rejected->state().founding;
            check(founding.requested_seed==1&&founding.attempts==1&&!founding.accepted,
                  "seed 1 was not judged as the first candidate");
            check(rejected->state().world.seed==1,"rejected candidate was not seeded with the request");
            check(founding.report.ore[gold]==0&&founding.report.ore[silver]==0,
                  "seed 1 rejection is not the missing gold and silver minimum");
        }
        {
            auto rejected=std::make_unique<genesis::integrated::Simulation>();
            check(!rejected->create(2,1),"seed 2 met every founding minimum");
            const auto& founding=rejected->state().founding;
            check(founding.report.ore[silver]==0&&founding.report.ore[gold]>=genesis::world_admission::min_mineral_units,
                  "seed 2 rejection is not the missing silver minimum");
        }
        auto expect=[&](std::uint64_t requested,std::uint64_t accepted,unsigned attempts,std::uint64_t terrain) {
            auto founded=std::make_unique<genesis::integrated::Simulation>();
            check(founded->create(requested),"full admission rejected");
            const auto& founding=founded->state().founding;
            check(founding.requested_seed==requested&&founding.accepted_seed==accepted&&
                  founding.attempts==attempts&&founded->state().world.seed==accepted,
                  "accepted seed is not the seed stored on the world");
            check(genesis::terrain_probe::fingerprint(founded->state().terrain)==terrain,
                  "accepted geography changed");
            auto honored=std::make_unique<genesis::integrated::Simulation>();
            check(honored->create(accepted),"replaying the accepted seed was rejected");
            check(honored->state().founding.attempts==1&&
                  honored->state().world.seed==accepted&&
                  genesis::terrain_probe::fingerprint(honored->state().terrain)==terrain,
                  "the accepted seed is not itself an admitted world");
        };
        expect(1,13853504234951665880ULL,2,2553105059996411476ULL);
        expect(2,74980063061666180ULL,2,9242036582855576110ULL);
        expect(3,3,1,12667776323945136346ULL);
        std::cout<<"PASS full engine profile and year accounting\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"FAIL full engine "<<e.what()<<'\n';
        return 1;
    }
}
