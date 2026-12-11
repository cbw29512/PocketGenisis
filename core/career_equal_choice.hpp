#pragma once
#include "decision_probability.hpp"
#include "rng.hpp"

namespace genesis::career {
// Only equally ranked, already admissible opportunities belong here.
// Exact uniform selection by rejection of the unused D100 tail; no
// world RNG mutation, no draw for a single candidate, no new vacancy.
template<std::size_t N> struct EqualChoices {
    static_assert(N>0&&N<=decision_probability::faces);
    std::array<unsigned,N> ids{};
    unsigned count{};
    void clear() noexcept {count=0;}
    void add(unsigned id) noexcept {if(count<N)ids[count++]=id;}
    unsigned select(std::uint64_t seed,std::uint64_t pixel,std::uint64_t tick,
                    std::uint64_t domain,unsigned absent) const noexcept {
        if(!count)return absent;
        if(count==1)return ids[0];
        Rng root{seed^domain};
        Rng individual{root.next()^pixel};
        Rng moment{individual.next()^tick};
        const unsigned limit=decision_probability::faces-
            decision_probability::faces%count;
        std::uint32_t face{};
        do {
            if(!moment.bounded(decision_probability::faces,face))return absent;
        }while(face>=limit);
        return ids[face%count];
    }
};
}
