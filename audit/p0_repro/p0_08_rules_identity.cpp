// P0-8 (new in this review): rule-changing probe macros are not bound into the
// checkpoint rules identity. storage/integrated_checkpoint.hpp:89-123 derives
// `rules` only from a handful of housing/tool/care/gestation macros, so builds
// with e.g. -DPG_WILDLIFE_BREEDING_PROBE or -DPG_HABITAT_ECOLOGY_PROBE write
// layout=1 rules=1 exactly like the default build and silently accept each
// other's saves, then continue the world under different laws.
// Modes:  write <file> <ticks>   (run seed 9 and save)
//         read  <file>           (decode; exit 0 if rejected = fixed, 1 if accepted)
#include "storage/integrated_checkpoint.hpp"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <memory>
using namespace genesis;
int main(int argc, char** argv) {
    namespace ck = storage::integrated_checkpoint;
    if (argc >= 4 && !std::strcmp(argv[1], "write")) {
        auto sim = std::make_unique<integrated::Simulation>();
        if (!sim->create(9)) return 2;
        const long n = std::atol(argv[3]);
        for (long i = 0; i < n; ++i) if (!sim->step(60)) return 2;
        auto b = ck::encode(*sim, 1);
        std::ofstream(argv[2], std::ios::binary).write(reinterpret_cast<const char*>(b.data()), long(b.size()));
        std::printf("wrote layout=%u rules=%u bytes=%zu wildlife=%llu\n", unsigned(ck::version), unsigned(ck::rules), b.size(),
                    (unsigned long long)wildlife::population(sim->state().wild));
        return 0;
    }
    if (argc >= 3 && !std::strcmp(argv[1], "read")) {
        std::ifstream in(argv[2], std::ios::binary);
        storage::Bytes b((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        auto d = ck::decode(b);
        std::printf("reader layout=%u rules=%u accepted=%d\n", unsigned(ck::version), unsigned(ck::rules), bool(d.simulation));
        return d.simulation ? 1 : 0;
    }
    return 2;
}
