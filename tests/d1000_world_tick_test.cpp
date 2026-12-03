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
        if(started||finished||s.attempts||s.successes||s.failures||s.job.active)
            throw std::runtime_error("watchers conducted research");
        if(s.attempts!=s.successes+s.failures+s.abandoned+unsigned(s.job.active))
            throw std::runtime_error("research accounting mismatch");
        std::uint64_t draws=0;
        for(std::uint32_t c=0;c<s.community_count;++c)
            for(unsigned k=0;k<tech_count;++k) {
                const auto& tech=s.communities[c].annual[k];
                const auto base=static_cast<probability::BasisPoints>(rules[k].chance*100u);
                const auto threshold=probability::annual_research_threshold({base,0,1,true,true});
                if(tech.configured_ppm!=tech.attempts*std::uint64_t(base)*100u ||
                   tech.effective_ppm!=tech.attempts*std::uint64_t(threshold)*1000u)
                    throw std::runtime_error("world-tick probability exposure mismatch");
                draws+=tech.attempts;
            }
        if(draws||s.community_count)
            throw std::runtime_error("watcher run opened a community");
        std::cout<<"PASS native d1000 world tick integration\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"FAIL native d1000 world tick: "<<e.what()<<'\n';
        return 1;
    }
}
