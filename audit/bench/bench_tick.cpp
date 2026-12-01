// Host tick-cost benchmark (outside the repo). Measures wall time per
// integrated tick, grouped by living-population band, plus checkpoint encode
// cost/size. Usage: bench SEED YEARS CADENCE
#include "storage/integrated_checkpoint.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <vector>
using namespace genesis;
using clk = std::chrono::steady_clock;
int main(int argc, char** argv) {
    const auto seed = std::strtoull(argv[1], nullptr, 10);
    const auto years = std::strtoull(argv[2], nullptr, 10);
    const auto cadence = std::strtoull(argv[3], nullptr, 10);
    auto sim = std::make_unique<integrated::Simulation>();
    if (!sim->create(seed)) { std::puts("founding rejected"); return 2; }
    std::map<unsigned, std::vector<float>> band; // living/16 -> us per tick
    const auto end = years * ticks_per_year;
    double enc_ms_max = 0, enc_ms_sum = 0; unsigned enc_n = 0; std::size_t bytes = 0;
    std::printf("profile descendant_capacity=%zu history_capacity=%zu sizeof(State)=%zu\n",
                descendant_capacity, history_capacity, sizeof(integrated::State));
    while (sim->state().world.tick < end) {
        const auto t0 = clk::now();
        if (!sim->step(cadence)) { std::printf("step failed at %llu\n", (unsigned long long)sim->state().world.tick); break; }
        const auto us = std::chrono::duration<float, std::micro>(clk::now() - t0).count();
        const auto living = unsigned(sim->state().world.descendant_count + 2);
        band[living / 32].push_back(us);
        if (sim->state().world.tick % (ticks_per_year / 4) == 0) {
            const auto e0 = clk::now();
            auto b = storage::integrated_checkpoint::encode(*sim, 1);
            const double ms = std::chrono::duration<double, std::milli>(clk::now() - e0).count();
            enc_ms_max = std::max(enc_ms_max, ms); enc_ms_sum += ms; ++enc_n; bytes = b.size();
        }
        const auto& w = sim->state().world;
        if (w.descendant_count + w.pregnancy_count >= descendant_capacity ||
            w.descendant_count + w.archive_count + w.pregnancy_count >= history_capacity) {
            std::printf("capacity reached at year %.1f\n", double(w.tick) / ticks_per_year); break; }
    }
    std::printf("living_band,ticks,p50_us,p99_us,max_us,mean_us\n");
    for (auto& [k, v] : band) {
        std::sort(v.begin(), v.end()); double s = 0; for (auto x : v) s += x;
        std::printf("%u-%u,%zu,%.1f,%.1f,%.1f,%.1f\n", k * 32, k * 32 + 31, v.size(), v[v.size() / 2],
                    v[std::min(v.size() - 1, v.size() * 99 / 100)], v.back(), s / v.size());
    }
    std::printf("checkpoint_bytes=%zu encode_ms_mean=%.2f encode_ms_max=%.2f samples=%u\n",
                bytes, enc_n ? enc_ms_sum / enc_n : 0.0, enc_ms_max, enc_n);
}
