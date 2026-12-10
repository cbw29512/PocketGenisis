#pragma once
#include "rng.hpp"
#include <cstdint>

namespace genesis::personal_event_opportunity {
// Optional experiences only. Actual source events MUST bypass this gate.
// Provisional frequency input; not an event generator or admission owner.
inline constexpr unsigned version=1,faces=100,baseline_faces=10;
inline constexpr std::uint64_t domain=UINT64_C(0x504552534F505031);
struct Result {
    bool eligible{},accepted{};
    unsigned roll{}; // displayed D100, zero means no eligible draw
};
constexpr Result classify(bool eligible,unsigned face,unsigned winning=baseline_faces) noexcept {
    if(!eligible||!face||face>faces||winning>=faces)return {};
    return {true,face<=winning,face};
}
// Stable per Pixel-year, so retrying a refused opportunity on a later
// tick cannot improve the result. Future owner must persist consumption;
// this helper never commits events or modifies shared simulation RNG.
inline Result evaluate(std::uint64_t seed,std::uint64_t pixel,std::uint64_t year,
        bool eligible,unsigned winning=baseline_faces) noexcept {
    if(!eligible||pixel<3||!year||winning>=faces)return {};
    Rng root{seed^domain};Rng actor{root.next()^pixel};Rng draw{actor.next()^year};
    std::uint32_t face{};
    if(!draw.bounded(faces,face))return {};
    return classify(true,face+1,winning);
}
}
