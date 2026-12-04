// Longer-horizon digests of the default persistable profile, captured from
// commit bb5b9de (integrated::Simulation::step, before world_step). Seeds 1
// and 2, through 25 simulated years. Digest is FNV-1a 64 of integrated
// checkpoint rules 1, generation fixed at 1. Years 1 and 3 match the
// three-year golden table.
#include "../../storage/integrated_checkpoint.hpp"
#include <cstdint>
#include <cstdio>
#include <memory>
namespace {
std::uint64_t fnv1a(const std::uint8_t* data,std::size_t size) noexcept {
    std::uint64_t hash=14695981039346656037ull;
    for(std::size_t i=0;i<size;++i){hash^=data[i];hash*=1099511628211ull;}
    return hash;
}
}
int main() {
    using namespace genesis;
    constexpr unsigned years=25;
    constexpr std::uint64_t cadence=60;
    for(auto seed: {1ull,2ull}) {
        auto sim=std::make_unique<integrated::Simulation>();
        if(!sim->create(seed)){std::fprintf(stderr,"create failed seed %llu\n",(unsigned long long)seed);return 1;}
        for(unsigned year=1;year<=years;++year) {
            const auto end=static_cast<std::uint64_t>(year)*ticks_per_year;
            while(sim->state().world.tick<end) {
                if(!world_step::step(*sim,cadence)) {
                    std::fprintf(stderr,"step failed seed %llu tick %llu\n",
                        (unsigned long long)seed,(unsigned long long)sim->state().world.tick);
                    return 1;
                }
            }
            const bool recorded=year==1||year==3||year==10||year==25;
            if(!recorded) continue;
            const auto bytes=storage::integrated_checkpoint::encode(*sim,1);
            const auto digest=fnv1a(bytes.data(),bytes.size());
            std::printf("HORIZON seed %llu year %u digest 0x%016llx\n",
                (unsigned long long)seed,year,(unsigned long long)digest);
        }
    }
    std::puts("PASS persistable horizon digest collection");
    return 0;
}
