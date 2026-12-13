#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace genesis::probability {
// Basis points preserve half a d1000 point until final resolution.
using BasisPoints = std::int32_t;
inline constexpr BasisPoints full = 10000;
inline constexpr std::uint32_t faces = 1000;
struct TechnologyModifier {
    BasisPoints benefit{};
    BasisPoints counterweight{};
};
// Revised ordinary technology scale for new operational integrations.
constexpr TechnologyModifier ordinary_level_v2(unsigned level) noexcept {
    return level<=5?TechnologyModifier{BasisPoints(level*100),BasisPoints(level*50)}:
                    TechnologyModifier{};
}
// Legacy research profiles retain their qualified scale until versioned.
constexpr TechnologyModifier ordinary_level(unsigned level) noexcept {
    // Invalid levels cannot silently grant additional benefits.
    return level <= 5 ? TechnologyModifier{BasisPoints(level*10), BasisPoints(level*5)}
                      : TechnologyModifier{};
}
// One authoritative level policy for the unified engine. Legacy comparison
// profiles retain their exact historical coefficients for replay.
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline constexpr unsigned ordinary_runtime_version=2;
constexpr TechnologyModifier operating_level(unsigned level) noexcept {return ordinary_level_v2(level);}
#else
inline constexpr unsigned ordinary_runtime_version=1;
constexpr TechnologyModifier operating_level(unsigned level) noexcept {return ordinary_level(level);}
#endif
// Deterministic fractional benefit for small integer physical effects.
// One owner carries only the remainder; no random draw or rounded-up
// free output. Call only for actual paid, usable base production.
struct FractionalBenefit {unsigned extra{},remainder{};};
constexpr FractionalBenefit fractional_benefit(unsigned base,unsigned level,unsigned remainder) noexcept {
    if(level>5||remainder>=unsigned(full))return {};
    const auto accumulated=std::uint64_t(base)*ordinary_level_v2(level).benefit+remainder;
    return {static_cast<unsigned>(accumulated/full),static_cast<unsigned>(accumulated%full)};
}
// Preserve both outcomes on an eligible uncertain disease draw. Existing
// baseline zero/certainty remains untouched; no extra roll or free treatment.
constexpr unsigned prevention_adjusted(unsigned baseline,unsigned reduction) noexcept {
    if(!baseline||baseline>=full)return baseline;
    return reduction>=baseline?1u:baseline-reduction;
}
// Shared signed adjustment: clamp once, preserving fractions until the die boundary.
// Inputs may be accumulated in wide arithmetic; even INT64 extrema are safe.
constexpr BasisPoints adjusted_chance(BasisPoints baseline,std::int64_t delta) noexcept {
    if(baseline<0||baseline>full)return 0;
    return delta<=-std::int64_t(baseline)?0:delta>=std::int64_t(full)-baseline?full:
        static_cast<BasisPoints>(baseline+delta);
}
constexpr std::uint32_t threshold(BasisPoints chance) noexcept {
    // Round down only at the final roll boundary.
    return chance <= 0 ? 0u : chance >= full ? faces
         : static_cast<std::uint32_t>(chance/10);
}
constexpr std::uint32_t research_threshold(BasisPoints chance) noexcept {
    // Research never becomes certain; ineligible work remains impossible.
    const auto value = threshold(chance);
    return value >= faces ? faces-1 : value;
}
// One checked binary gate for native dice and explicitly retained precision
// exceptions. This resolves a supplied face only; the owner controls cadence,
// eligibility, RNG consumption and the actual consequence.
template<std::uint32_t Faces>
constexpr bool succeeds_on(std::uint32_t zero_based_roll,
                           std::uint32_t winning_faces) noexcept {
    static_assert(Faces>0,"nonzero die required");
    return zero_based_roll<Faces&&winning_faces<=Faces&&zero_based_roll<winning_faces;
}
constexpr bool succeeds(std::uint32_t zero_based_roll,
                        std::uint32_t winning_faces) noexcept {
    return succeeds_on<faces>(zero_based_roll,winning_faces);
}
// Shared pure table lookup for D10, D100, D1000 and explicitly
// versioned precision exceptions. Counts are exact, conditional face
// allocations, not independent event probabilities. No RNG or side effects.
// A variable ticket range preserves exact existing stock/utility weights.
// Validate the entire allocation, including any suffix after the selected
// interval. A failed lookup never publishes a partial selection.
template<class Weight,std::size_t N>
constexpr bool select_ticket(const std::array<Weight,N>& counts,unsigned total_faces,
                             unsigned roll,std::size_t& selected) noexcept {
    static_assert(N>0&&std::is_integral<Weight>::value&&std::is_unsigned<Weight>::value,
                  "nonempty unsigned dice table required");
    selected=N;
    if(!total_faces||roll>=total_faces)return false;
    unsigned total=0;
    std::size_t candidate=N;
    for(std::size_t i=0;i<N;++i){
        const auto n=counts[i];
        if(n>total_faces-total)return false;
        total+=static_cast<unsigned>(n);
        if(candidate==N&&roll<total)candidate=i;
    }
    if(total!=total_faces||candidate==N)return false;
    selected=candidate;return true;
}
template<unsigned Faces,std::size_t N>
constexpr bool select_face(const std::array<unsigned,N>& counts,unsigned roll,
                           std::size_t& selected) noexcept {
    static_assert(Faces>0,"nonzero die required");
    return select_ticket(counts,Faces,roll,selected);
}
// Provisional conservative workforce curve: each doubling adds one
// percent relative to the existing chance, not one percentage point.
// Input is actual equivalent annual contributors, not population.
constexpr unsigned workforce_bonus_percent(std::uint32_t contributors) noexcept {
    std::uint64_t n = std::uint64_t(contributors) + 1;
    unsigned bonus = 0;
    while (n > 1) { n >>= 1; ++bonus; }
    return bonus;
}
// Population is a pool of potential contributors, not additional paid labor.
// Reuse the larger of the two logarithmic bonuses to avoid counting a paid
// researcher twice. A zero population input preserves the legacy rule.
inline constexpr unsigned population_policy_version=1;
constexpr unsigned research_scale_bonus(std::uint32_t workers,std::uint32_t population) noexcept {
    return workforce_bonus_percent(workers>population?workers:population);
}
struct ResearchInput {
    BasisPoints base_chance{};
    BasisPoints relevant_modifier{};
    std::uint32_t equivalent_contributors{};
    bool prerequisites_met{};
    bool work_paid{};
    std::uint32_t eligible_population{};
};
constexpr std::uint32_t annual_research_threshold(ResearchInput input) noexcept {
    if (!input.prerequisites_met || !input.work_paid ||
        !input.equivalent_contributors || input.base_chance <= 0) return 0;
    // Wide arithmetic prevents overflow from accumulated modifiers.
    const auto adjusted = std::int64_t(input.base_chance) + input.relevant_modifier;
    if (adjusted <= 0) return 0;
    const auto weighted = adjusted *
        (100 + research_scale_bonus(input.equivalent_contributors,input.eligible_population)) / 100;
    return research_threshold(weighted >= full ? full : BasisPoints(weighted));
}
} // namespace genesis::probability
