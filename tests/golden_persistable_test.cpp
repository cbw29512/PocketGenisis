// Golden digests for the physical-surface integrated profile. Profile:
// integrated::Simulation, research cadence 60, checkpoint schema version 2,
// physical movement/aquatic rules 4. Digest is FNV-1a 64 of canonical
// checkpoint bytes (generation fixed at 1) at each year boundary.
#include "../storage/integrated_checkpoint.hpp"
#include <cstdint>
#include <cstdio>
#include <memory>
namespace {
std::uint64_t fnv1a(const std::uint8_t* data,std::size_t size) noexcept {
    std::uint64_t hash=14695981039346656037ull;
    for(std::size_t i=0;i<size;++i){hash^=data[i];hash*=1099511628211ull;}
    return hash;
}
struct Sample {std::uint64_t seed;unsigned year;std::uint64_t digest;};
// Historical checkpoint-v1 reference retained. Physical-surface worlds
// intentionally have a different schema and geography, not a bug fix
// that should reproduce these old bytes.
[[maybe_unused]] constexpr Sample legacy_v1[]={
    {1,1,0xe299fbd145699271ull},{1,2,0xe0d37f80431dcf8aull},{1,3,0x003183dc4484f2abull},
    {2,1,0xfc2dd1f61b7edd4dull},{2,2,0x86f482be51a55713ull},{2,3,0xe8a5c5c2cf1b353dull},
    {5,1,0x83549437542993adull},{5,2,0x9e166d74457f4391ull},{5,3,0x77e8a142c3543a00ull},
    {42,1,0x8f48a0ae43624f94ull},{42,2,0xeb2fcd69210929ccull},{42,3,0x372f0ef11ae90715ull},
};
// Requalified after the land-only movement and marine-fish rule updates;
// these are replay identity checks, not population calibration.
constexpr Sample expected[]={
    {1,1,0x128023104997fe84ull},{1,2,0x7a37f71c331e951dull},{1,3,0x92c5b3995df457fdull},
    {2,1,0xe2dc16f0f9f0fe4dull},{2,2,0xe81f636e59405db7ull},{2,3,0xf1d7f51bbe1b4a4aull},
    {5,1,0x7f4145ac06fbfbd9ull},{5,2,0x8d561ea38c9dcc3cull},{5,3,0xf37ca1cbf4facb99ull},
    {42,1,0x6c486d90c2800b5dull},{42,2,0x9691ee3858899db9ull},{42,3,0x9f91647abe18f4aeull},
};
static_assert(genesis::storage::integrated_checkpoint::version==2,
              "physical surface candidate must use distinct checkpoint identity");
}
int main() {
    using namespace genesis;
    constexpr unsigned years=3;
    constexpr std::uint64_t cadence=60;
    std::size_t n=0;
    for(auto seed: {1ull,2ull,5ull,42ull}) {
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
            const auto bytes=storage::integrated_checkpoint::encode(*sim,1);
            const auto digest=fnv1a(bytes.data(),bytes.size());
            [[maybe_unused]] const auto& sample=expected[n++];
#ifdef PG_PRINT_PERSISTABLE_DIGESTS
            std::printf("PERSISTABLE seed=%llu year=%u digest=0x%016llx\\n",
                (unsigned long long)seed,year,(unsigned long long)digest);
#else
            if(sample.seed!=seed||sample.year!=year||sample.digest!=digest) {
                std::fprintf(stderr,"persistable mismatch seed %llu year %u got 0x%016llx\n",
                    (unsigned long long)seed,year,(unsigned long long)digest);
                return 1;
            }
#endif
        }
    }
    if(n!=sizeof(expected)/sizeof(expected[0])){std::fputs("persistable sample count\n",stderr);return 1;}
    std::puts("PASS persistable golden digests");
    return 0;
}
