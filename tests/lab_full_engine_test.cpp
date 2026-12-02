#include "../tools/lab_full_statistics.hpp"
#include <iostream>
#include <memory>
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
        static_assert(genesis::descendant_capacity==4096,"lab profile uses the disposable 4096 living cap");
        static_assert(genesis::history_capacity==8192,"lab profile uses the disposable 8192 history cap");
        static_assert(genesis::history_capacity<0x8000,"history index high bit stays reserved");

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
            sim->state(),1,0,sim->state().world.descendant_count+2,cadence,0,"year");
        const auto& w=sim->state().world;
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
              unsigned(knowledge.job.active),"research job accounting broke");
        check(row.research_active==unsigned(knowledge.job.active),"active research job was dropped");
        check(row.research_attempts==row.research_successes+row.research_failures+
              row.research_abandoned+row.research_active,"year row drops a research outcome");
        check(row.annual_attempts==row.annual_failures+row.annual_advances,
              "annual outcomes do not match attempts");
        check(row.rules_id==genesis::world_step::persistable_rules_id,"rules id drifted");
        check(row.food+row.water+row.wood+row.stone>0,"founding stocks missing");
        std::cout<<"PASS full engine profile and year accounting\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"FAIL full engine "<<e.what()<<'\n';
        return 1;
    }
}
