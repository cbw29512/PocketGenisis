#define PG_D1000_RESEARCH_PROBE
#include "../core/discovery_work.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
using namespace genesis::discovery;
int main() {
    try {
        auto w=std::unique_ptr<World>(new World);
        genesis::initialize(*w,42);
        State s{};
        Production p{};
        Event e{};
        unsigned started=0,finished=0;
        // Exercise real survival, lifecycle and renewal rather than manually
        // advancing the clock or manufacturing research work.
        for(unsigned i=0;i<4320;++i) {
            const auto previous=w->tick;
            if(!step_with_research(*w,s,p,e,probe_cadence))
                throw std::runtime_error("world tick rejected");
            if(w->tick!=previous+1)
                throw std::runtime_error("clock did not advance exactly once");
            if(e.kind==EventKind::started) ++started;
            if(e.kind==EventKind::discovered||e.kind==EventKind::learned||
               e.kind==EventKind::failed) ++finished;
        }
        if(!started||!finished)
            throw std::runtime_error("fixture did not exercise research completion");
        if(s.attempts!=started||s.successes+s.failures!=finished||
           s.attempts!=s.successes+s.failures+s.abandoned+unsigned(s.job.active))
            throw std::runtime_error("research accounting mismatch");
        std::uint64_t draws=0,failures=0,advances=0,expected_ppm=0;
        for(const auto& owner:s.annual)
            for(unsigned k=0;k<tech_count;++k) {
                const auto& tech=owner[k];
                if(tech.attempts>1||tech.level>1)
                    throw std::runtime_error("duplicate annual advancement");
                // The current native probe uses statless founder base odds
                // and one paid contributor, independent of the resulting roll.
                const auto base=static_cast<probability::BasisPoints>(rules[k].chance*100u);
                const auto threshold=probability::annual_research_threshold({base,0,1,true,true});
                if(tech.configured_ppm!=tech.attempts*std::uint64_t(base)*100u ||
                   tech.effective_ppm!=tech.attempts*std::uint64_t(threshold)*1000u)
                    throw std::runtime_error("world-tick probability exposure mismatch");
                draws+=tech.attempts;failures+=tech.failures;advances+=tech.advances;
                expected_ppm+=tech.effective_ppm;
            }
        if(draws!=finished||failures!=s.failures||advances!=s.successes||!expected_ppm)
            throw std::runtime_error("world-tick roll reconciliation mismatch");
        std::cout<<"PASS native d1000 world tick integration\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"FAIL native d1000 world tick: "<<e.what()<<'\n';
        return 1;
    }
}
