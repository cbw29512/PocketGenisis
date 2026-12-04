// Golden digests of the default persistable profile, captured before the
// world-step consolidation. Profile: integrated::Simulation, research
// cadence 60, integrated checkpoint rules 1. That is the unflagged host
// integrated world and the laws compiled into elecrow_s3_integrated_sd_probe
// and elecrow_s3_persistent_observer. Digest is FNV-1a 64 of the canonical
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
// Independently measured by terrain-candidate-evidence run 47264880887:
// 12 exact checkpoint roundtrips and 60-tick resumed continuations passed.
// Four shared samples also match the existing 25-year horizon table.
// These values are not population calibration or a new production baseline.
constexpr Sample expected[]={
    {1,1,0x6cccb6a31c8c4e19ull},{1,2,0xf9d97272c4dad036ull},{1,3,0x5c66c14771e29910ull},
    {2,1,0x07ce2e08e8e7e509ull},{2,2,0x9dd6543e5c2ce840ull},{2,3,0xda58c5a8010296a4ull},
    {5,1,0x6fe3f8ce26d9e52aull},{5,2,0x9cfbb55eb4e34e4full},{5,3,0x3e7283d694f58a00ull},
    {42,1,0x1804df5f160cf1b8ull},{42,2,0x1819aae31442a9fdull},{42,3,0x4574040323235ea1ull},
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
            std::printf("PERSISTABLE seed=%llu year=%u digest=0x%016llx\n",
                (unsigned long long)seed,year,(unsigned long long)digest);
#else
            if(sample.seed!=seed||sample.year!=year||sample.digest!=digest) {
                std::fprintf(stderr,"persistable mismatch seed %llu year %u got 0x%016llx\n",
                    (unsigned long long)seed,year,(unsigned long long)digest);
                return 1;
            }
        }
    }
#endif
    if(n!=sizeof(expected)/sizeof(expected[0])){std::fputs("persistable sample count\n",stderr);return 1;}
    std::puts("PASS persistable golden digests");
    return 0;
}
