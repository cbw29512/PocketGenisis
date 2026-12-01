#include "../../core/probability.hpp"
using namespace genesis::probability;
static_assert(ordinary_level(0).benefit == 0);
static_assert(ordinary_level(1).benefit == 10);
static_assert(ordinary_level(1).counterweight == 5);
static_assert(ordinary_level(5).benefit == 50);
static_assert(ordinary_level(5).counterweight == 25);
static_assert(ordinary_level(6).benefit == 0);
static_assert(threshold(ordinary_level(5).benefit*2) == 10);
static_assert(threshold(ordinary_level(5).counterweight*2) == 5);
static_assert(threshold(-1) == 0);
static_assert(threshold(9) == 0);
static_assert(threshold(10) == 1);
static_assert(research_threshold(10000) == 999);
static_assert(research_threshold(0) == 0);
static_assert(succeeds(0,1));
static_assert(!succeeds(1,1));
static_assert(!succeeds(999,999));
static_assert(!succeeds(1000,1000));
int main() { return 0; }
