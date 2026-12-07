#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

namespace genesis::decision_probability {
// Candidate for discrete personal decisions. Eligibility and baseline
// readiness come from the action owner; traits only shift relative weights.
inline constexpr unsigned version=1, faces=100, minimum_factor=50, maximum_factor=150;
template<std::size_t N> struct ChoiceWeights {
    std::array<unsigned,N> baseline{},factor{};
    std::array<bool,N> eligible{};
};
template<std::size_t N> struct Distribution {
    bool valid{};
    std::array<unsigned,N> count{};
};
// Neutral trait (50) means 100%; opposite preferences are symmetric.
// Sign/direction is explicit in the caller, never inferred from a trait name.
inline constexpr unsigned trait_factor(unsigned trait,bool positive=true) noexcept {
    if(trait>100)return 0;
    return minimum_factor+(positive?trait:100u-trait);
}
template<std::size_t N>
inline Distribution<N> allocate(const ChoiceWeights<N>& in) noexcept {
    static_assert(N>0&&N<=faces,"d100 can represent at most 100 positive choices");
    Distribution<N> out{};
    std::array<unsigned,N> weight{},remainder{};
    unsigned total=0,active=0;
    for(std::size_t i=0;i<N;++i){
        if(in.baseline[i]>100||in.factor[i]<minimum_factor||in.factor[i]>maximum_factor)return {};
        if(!in.eligible[i]||!in.baseline[i])continue;
        weight[i]=in.baseline[i]*in.factor[i];
        total+=weight[i];++active;
    }
    if(!active)return out;
    const unsigned distributable=faces-active;
    unsigned assigned=active;
    for(std::size_t i=0;i<N;++i){
        if(!weight[i])continue;
        // One face reserved for each positive eligible action. Distribute
        // remaining faces by exact integer largest remainder, stable tie order.
        const unsigned scaled=distributable*weight[i];
        out.count[i]=1+scaled/total;
        remainder[i]=scaled%total;
        assigned+=scaled/total;
    }
    while(assigned<faces){
        std::size_t best=N;
        for(std::size_t i=0;i<N;++i)
            if(remainder[i]&&(best==N||remainder[i]>remainder[best]))best=i;
        if(best==N)return {};
        ++out.count[best];remainder[best]=0;++assigned;
    }
    out.valid=true;return out;
}
template<std::size_t N>
inline bool select(const Distribution<N>& d,unsigned roll,std::size_t& selected) noexcept {
    selected=N;
    if(!d.valid||roll>=faces)return false;
    unsigned total=0;
    for(auto n:d.count){if(n>faces-total)return false;total+=n;}
    if(total!=faces)return false;
    for(std::size_t i=0;i<N;++i){
        if(roll<d.count[i]){selected=i;return true;}
        roll-=d.count[i];
    }
    return false;
}
}
