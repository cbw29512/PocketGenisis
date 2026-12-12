#pragma once
#include "decision_probability.hpp"
#include "career_selection.hpp"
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
    static_assert(N>0&&N<=1000,"bounded career catalogue");
    if constexpr(N>d::faces){
        // Do not truncate a long catalogue to its first hundred careers.
        // Compact the real local opportunities; most Pixels still use the
        // exact same single-D100 choice and tie rule as the smaller table.
        std::array<unsigned,N> indices{};
        d::ChoiceWeights<d::faces> compact{};
        compact.factor.fill(100);
        unsigned count=0,total=0;
        for(unsigned i=0;i<N;++i){
            if(inputs.baseline[i]>100||inputs.factor[i]<d::minimum_factor||
               inputs.factor[i]>d::maximum_factor)return N;
            if(!inputs.eligible[i]||!inputs.baseline[i])continue;
            indices[count]=i;
            if(count<d::faces){
                compact.baseline[count]=inputs.baseline[i];
                compact.factor[count]=inputs.factor[i];
                compact.eligible[count]=true;
            }
            ++count;total+=inputs.baseline[i]*inputs.factor[i];
        }
        if(!count)return N;
        if(count<=d::faces){
            const auto selection=choose_work(compact,seed,pixel,tick,domain);
            return selection<count?indices[selection]:N;
        }
        // More than a hundred genuine local offers cannot fit a single D100.
        // Draw successive D100 digits and reject the incomplete tail. This
        // selects exactly by positive readiness/personality weights, even
        // across group boundaries, without an invented large-sided die.
        Rng root{seed^domain};
        Rng person{root.next()^pixel};
        Rng moment{person.next()^tick};
        std::uint32_t digit{};
        std::uint64_t range=100;
        while(range<total)range*=100;
        const auto limit=range-range%total;
        std::uint64_t sample{};
        do{
            sample=0;
            for(auto span=range;span>1;span/=100){
                if(!moment.bounded(d::faces,digit))return N;
                sample=sample*100+digit;
            }
        }while(sample>=limit);
        auto offset=sample%total;
        for(unsigned n=0;n<count;++n){
            const auto i=indices[n],weight=inputs.baseline[i]*inputs.factor[i];
            if(offset<weight)return i;
            offset-=weight;
        }
        return N;
    }else{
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
// Each live work owner supplies one row. This keeps pressure, eligibility and
// personality together (no three separate arrays to maintain for every job).
struct LocalWorkOffer {
    unsigned pressure{},aptitude{},factor{100};
    bool available{};
};
template<std::size_t N> inline unsigned choose_local_work(
        const std::array<LocalWorkOffer,N>& offers,std::uint64_t seed,
        std::uint64_t pixel,std::uint64_t tick,std::uint64_t domain) noexcept {
    decision_probability::ChoiceWeights<N> inputs{};
    for(unsigned i=0;i<N;++i){
        const auto& offer=offers[i];
        if(offer.pressure>scale||offer.aptitude>100)return N;
        inputs.baseline[i]=selection::readiness_weight(offer.pressure,offer.aptitude);
        inputs.factor[i]=offer.factor;
        inputs.eligible[i]=offer.available;
    }
    return choose_work(inputs,seed,pixel,tick,domain);
}
}
