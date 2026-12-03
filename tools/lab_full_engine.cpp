#include "lab_full_statistics.hpp"
#include "lab_evidence.hpp"
#include "lab_horizon.hpp"
#include <algorithm>
#include <array>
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
// Read-only ledger diff. It does not draw, deposit, or change a deadline.
struct FoodWatch {
    struct Lot {std::uint64_t expiry{};std::uint8_t kind{};};
    std::array<Lot,genesis::storage::batches::slots*2> known{};
    unsigned known_count{};
    std::uint64_t fresh_deposited{},dried_completed{};
    std::uint64_t fresh_spoiled{},dried_spoiled{},unknown_spoiled{};
    std::uint64_t fresh_withdrawn{},dried_withdrawn{};
    std::uint8_t take(std::uint64_t expiry) {
        for(unsigned i=0;i<known_count;++i) if(known[i].expiry==expiry) {
            const auto kind=known[i].kind;
            known[i]=known[--known_count];
            known[known_count]={};
            return kind;
        }
        return 0;
    }
    void remember(std::uint64_t expiry,std::uint8_t kind) {
        if(known_count>=known.size()) return;
        known[known_count++]={expiry,kind};
    }
    void account(const genesis::storage::batches::Ledger& before,
                 const genesis::storage::batches::Ledger& after,std::uint64_t tick) {
        unsigned i=0,j=0;
        while(i<after.count||j<before.count) {
            if(i<after.count&&j<before.count&&after.expiry[i]==before.expiry[j]) { ++i;++j; continue; }
            if(j>=before.count||(i<after.count&&after.expiry[i]<before.expiry[j])) {
                const auto expiry=after.expiry[i++];
                const auto remain=expiry>tick?expiry-tick:0;
                std::uint8_t kind=0;
                if(remain==genesis::storage::batches::fresh_life) { kind=1;++fresh_deposited; }
                else if(remain==genesis::storage::batches::dried_life) { kind=2;++dried_completed; }
                remember(expiry,kind);
            } else {
                const auto expiry=before.expiry[j++];
                const auto kind=take(expiry);
                if(expiry<=tick) {
                    if(kind==1) ++fresh_spoiled;
                    else if(kind==2) ++dried_spoiled;
                    else ++unknown_spoiled;
                } else if(kind==1) ++fresh_withdrawn;
                else if(kind==2) ++dried_withdrawn;
            }
        }
    }
};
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
        std::uint64_t active_max=0,active_sum=0;
        FoodWatch food;
        auto emit=[&](const char* status) {
            const auto& state=sim->state();
            const auto year=state.world.tick/genesis::ticks_per_year;
            peak=std::max(peak,state.world.descendant_count+2);
            const YearRow row=genesis::lab::full_engine::capture(
                state,seed,year,peak,cadence,status,active_max,active_sum,
                food.fresh_deposited,food.dried_completed,food.fresh_spoiled,food.dried_spoiled);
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
            const auto lots_before=sim->state().reserve.lots;
            if(!genesis::world_step::step(*sim,cadence))
                throw std::runtime_error("step failed at "+std::to_string(sim->state().world.tick));
            evidence->step(*sim);
            const auto& state=sim->state();
            food.account(lots_before,state.reserve.lots,state.world.tick);
            const auto active=genesis::discovery::active_experiments(state.knowledge);
            active_sum+=active;
            if(active>active_max) active_max=active;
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
            active_max=0;
            active_sum=0;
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
        {
            std::uint64_t crop=0;
            for(const auto& field:done.farms.crops) crop+=field.food;
            std::uint64_t tile_food=0;
            for(const auto& tile:done.world.tiles) tile_food+=tile.food;
            std::ofstream spoil(stem+".spoil.csv");
            spoil.exceptions(std::ios::badbit|std::ios::failbit);
            spoil<<"crop_units,ecology_food,livestock_meat,tile_food,stored_food,"
                   "deposited,withdrawn,spoiled,meals,portable_consumed,portable_spoiled,"
                   "fresh_deposited,dried_completed,fresh_spoiled,dried_spoiled,unknown_spoiled,"
                   "fresh_withdrawn,dried_withdrawn,dried_units,drying_failed\n"
                 <<crop<<','<<done.ecology.food<<','<<done.animals.meat_produced<<','
                 <<tile_food<<','<<done.reserve.balance<<','
                 <<done.reserve.deposited<<','<<done.reserve.withdrawn<<','<<done.reserve.spoiled<<','
                 <<done.cooked.meals<<','<<done.world.supplies.consumed_food<<','
                 <<done.world.supplies.spoiled_food<<','
                 <<food.fresh_deposited<<','<<food.dried_completed<<','
                 <<food.fresh_spoiled<<','<<food.dried_spoiled<<','<<food.unknown_spoiled<<','
                 <<food.fresh_withdrawn<<','<<food.dried_withdrawn<<','
                 <<done.reserve.dried<<','<<done.reserve.drying_failed<<'\n';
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
