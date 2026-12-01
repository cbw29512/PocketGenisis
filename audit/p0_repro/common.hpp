// Shared helpers for the P0 regression harnesses. Lives OUTSIDE the repo.
// Convention: exit 0 = expected (fixed) behaviour, exit 1 = defect reproduced,
// exit 2 = harness/setup error. Each harness prints EXPECTED and ACTUAL lines.
#pragma once
#include <cstdio>
#include <cstdlib>
#define PG_EXPECT(cond, expected, ...) do { \
    std::printf("EXPECTED: %s\n", expected); std::printf("ACTUAL:   "); std::printf(__VA_ARGS__); std::printf("\n"); \
    if (!(cond)) { std::printf("RESULT:   FAIL (defect reproduced)\n"); return 1; } \
    std::printf("RESULT:   PASS\n"); return 0; } while (0)
#define PG_SETUP(cond, msg) do { if (!(cond)) { std::printf("SETUP ERROR: %s\n", msg); return 2; } } while (0)
