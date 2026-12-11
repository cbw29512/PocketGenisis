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
// First use the existing weighted D100 allocation. Equal raw weights
// share their combined allocated faces uniformly, removing catalog-order
// rounding bias (e.g. three equally weighted choices on a D100).
template<std::size_t N>
inline unsigned choose_work(const decision_probability::ChoiceWeights<N>& inputs,
        std::uint64_t seed,std::uint64_t pixel,std::uint64_t tick,
        std::uint64_t domain) noexcept {
    namespace d=decision_probability;
    const auto distribution=d::allocate(inputs);
    if(!distribution.valid)return N;
    unsigned active=0,only=N;
    for(unsigned i=0;i<N;++i)if(distribution.count[i]){++active;only=i;}
    if(active==1)return only;
    Rng root{seed^domain};
    Rng person{root.next()^pixel};
    Rng moment{person.next()^tick};
    std::uint32_t face{};std::size_t selected=N;
    if(!moment.bounded(d::faces,face)||!d::select(distribution,face,selected))return N;
    const auto weight=inputs.baseline[selected]*inputs.factor[selected];
    EqualChoices<N> tied{};
    for(unsigned i=0;i<N;++i)
        if(distribution.count[i]&&inputs.baseline[i]*inputs.factor[i]==weight)tied.add(i);
    return tied.select(seed,pixel,tick,domain^UINT64_C(0x455155414c574754),N);
}
}
