#include "lab_full_statistics.hpp"
#include "lab_evidence.hpp"
#include "lab_horizon.hpp"
#include <algorithm>
#include <chrono>
#include <cerrno>
#include <cstring>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <sys/resource.h>
#include <sys/stat.h>

namespace {
std::uint64_t number(const std::string& value,const char* name) {
    if(value.empty()||value.find_first_not_of("0123456789")!=std::string::npos)
        throw std::runtime_error(std::string("expected unsigned integer for ")+name);
    return std::stoull(value);
}
void require_directory(const std::string& path) {
    if(mkdir(path.c_str(),0755)!=0&&errno!=EEXIST)
        throw std::runtime_error("cannot create output directory "+path+": "+std::strerror(errno));
}
long peak_rss_kb() {
    rusage usage{};
    if(getrusage(RUSAGE_SELF,&usage)!=0) return -1;
    return usage.ru_maxrss;
}
}

int main(int argc,char** argv) {
    using genesis::lab::full_engine::YearRow;
    try {
        std::uint64_t seed=0,years=0,cadence=genesis::lab::full_engine::default_cadence;
        std::string output;
        bool saw_seed=false,saw_years=false;
        for(int i=1;i<argc;++i) {
            const std::string arg=argv[i];
            auto need=[&](const char* name) {
                if(i+1>=argc) throw std::runtime_error(std::string("missing value for ")+name);
                return std::string(argv[++i]);
            };
            if(arg=="--seed") { seed=number(need("--seed"),"--seed"); saw_seed=true; }
            else if(arg=="--years") { years=number(need("--years"),"--years"); saw_years=true; }
            else if(arg=="--cadence") cadence=number(need("--cadence"),"--cadence");
            else if(arg=="--output") output=need("--output");
            else throw std::runtime_error("unknown argument "+arg);
        }
        if(!saw_seed||!saw_years||output.empty()||!cadence)
            throw std::runtime_error("usage: lab-full-engine --seed N --years N --output DIR [--cadence N]");
        if(years==0||years>genesis::lab::max_civilization_years)
            throw std::runtime_error("years must be 1..10000");
        const auto end=years*genesis::ticks_per_year;
        if(!genesis::lab::horizon_valid(end,false))
            throw std::runtime_error("year horizon is not valid for a civilization run");
        require_directory(output);
        const auto stem=output+"/seed-"+std::to_string(seed);
        auto sim=std::make_unique<genesis::integrated::Simulation>();
        if(!sim->create(seed)) throw std::runtime_error("founding rejected");
        auto evidence=std::make_unique<genesis::lab::Evidence>(stem,sim->state(),"natural");
        std::ofstream csv(stem+".years.csv");
        std::ofstream json(stem+".years.json");
        std::ofstream research(stem+".research.csv");
        csv.exceptions(std::ios::badbit|std::ios::failbit);
        json.exceptions(std::ios::badbit|std::ios::failbit);
        research.exceptions(std::ios::badbit|std::ios::failbit);
        genesis::lab::full_engine::write_csv_header(csv);
        genesis::lab::full_engine::write_research_header(research);
        {
            std::ofstream events(stem+".event_catalog.csv");
            events.exceptions(std::ios::badbit|std::ios::failbit);
            genesis::lab::full_engine::write_event_catalog(events);
        }
        {
            std::ofstream gaps(stem+".gaps.csv");
            gaps.exceptions(std::ios::badbit|std::ios::failbit);
            genesis::lab::full_engine::write_accounting_gaps(gaps);
        }
        json<<'[';
        bool first=true;
        std::size_t peak=2;
        int stop=0;
        const auto run_began=std::chrono::steady_clock::now();
        auto year_began=run_began;
        std::uint64_t year_elapsed=0;
        auto emit=[&](const char* status) {
            const auto& state=sim->state();
            const auto year=state.world.tick/genesis::ticks_per_year;
            peak=std::max(peak,state.world.descendant_count+2);
            const YearRow row=genesis::lab::full_engine::capture(
                state,seed,year,peak,cadence,status);
            genesis::lab::full_engine::write_csv_row(csv,row);
            if(!first) json<<',';
            first=false;
            genesis::lab::full_engine::write_json_row(json,row);
            genesis::lab::full_engine::write_research_rows(research,state,year);
            csv.flush();
            json.flush();
            research.flush();
            std::cerr<<"seed="<<seed<<" accepted="<<row.accepted_seed
                     <<" year="<<row.year<<" tick="<<row.tick<<" status="<<row.status
                     <<" living="<<row.living<<" births="<<row.births<<" deaths="<<row.deaths
                     <<" discoveries="<<row.discoveries
                     <<" research_attempts="<<row.research_attempts
                     <<" research_successes="<<row.research_successes
                     <<" annual_attempts="<<row.annual_attempts
                     <<" annual_advances="<<row.annual_advances
                     <<" configured_ppm="<<row.configured_ppm
                     <<" admission_attempts="<<row.admission_attempts
                     <<" elapsed_ms="<<year_elapsed
                     <<" peak_rss_kb="<<peak_rss_kb();
            if(row.capacity_limit[0]) std::cerr<<" capacity="<<row.capacity_limit
                     <<" active_remaining="<<row.active_remaining
                     <<" history_remaining="<<row.history_remaining
                     <<" archive="<<row.archive_count;
            std::cerr<<'\n';
        };
        std::cerr<<"LAB full engine active="<<genesis::descendant_capacity+2
                 <<" history="<<genesis::history_capacity
                 <<" map="<<genesis::width<<'x'<<genesis::height
                 <<" cadence="<<cadence<<" years="<<years<<'\n';
        emit("start");
        while(sim->state().world.tick<end) {
            if(!genesis::world_step::step(*sim,cadence))
                throw std::runtime_error("step failed at "+std::to_string(sim->state().world.tick));
            evidence->step(*sim);
            const auto& state=sim->state();
            peak=std::max(peak,state.world.descendant_count+2);
            const auto headroom=genesis::admission_headroom(state.world);
            if(!headroom.valid) throw std::runtime_error("invalid capacity accounting");
            const bool capped=!headroom.active_remaining||!headroom.history_remaining;
            const bool year_end=state.world.tick%genesis::ticks_per_year==0;
            if(!capped&&!year_end) continue;
            year_elapsed=static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now()-year_began).count());
            if(!genesis::integrated::valid(state))
                throw std::runtime_error("boundary invariant failed");
            evidence->snapshot(state);
            if(capped) {
                emit("capacity_stop");
                stop=3;
                break;
            }
            emit(state.world.tick==end?"complete":"year");
            year_began=std::chrono::steady_clock::now();
            year_elapsed=0;
        }
        json<<"]\n";
        const auto& done=sim->state();
        const auto digest=genesis::lab::full_engine::world_digest(done);
        const auto wall_ms=static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now()-run_began).count());
        {
            std::ofstream manifest(stem+".manifest.csv");
            std::ofstream fingerprint(stem+".digest");
            manifest.exceptions(std::ios::badbit|std::ios::failbit);
            fingerprint.exceptions(std::ios::badbit|std::ios::failbit);
            manifest<<"requested_seed,accepted_seed,admission_attempts\n"
                    <<seed<<','<<done.world.seed<<','<<done.founding.attempts<<'\n';
            fingerprint<<digest<<'\n';
        }
        std::cerr<<"summary requested="<<seed
                 <<" accepted="<<done.world.seed
                 <<" attempts="<<done.founding.attempts
                 <<" digest="<<digest
                 <<" peak_rss_kb="<<peak_rss_kb()
                 <<" wall_ms="<<wall_ms<<'\n';
        return stop;
    } catch(const std::exception& e) {
        std::cerr<<"LAB FULL ENGINE FAILED "<<e.what()<<'\n';
        return 1;
    }
}
