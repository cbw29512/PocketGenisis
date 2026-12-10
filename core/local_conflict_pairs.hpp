#pragma once
#include "local_conflict.hpp"
#include <algorithm>

namespace genesis::local_conflict {
// Caller owns scratch storage; no persistent world fields, heap allocation
// or quadratic all-pairs scan. A claimant has only one first-priority need.
// The conservative pilot selects at most one pair per tile/resource/pulse.
inline constexpr std::uint64_t pair_domain=UINT64_C(0x504149524c4f4331);
static_assert(std::size_t(width)*height*2<=65536);
struct Claim {
    std::uint64_t pixel{},rank{};
    std::uint16_t key{};
};
struct Pair {
    std::uint64_t actor{},other{};
    Resource resource{};
    std::uint16_t x{},y{};
    std::size_t claimant_count{};
};
struct PairScratch {
    std::array<Claim,descendant_capacity> claims{};
    std::size_t size{};
};
// An admitted encounter must still be the first two ranked claimants for
// its physical tile/resource. Check the original bounded sorted claim
// snapshot rather than trusting an evidence sink's mutable pair metadata.
// The lookup is logarithmic plus the claimants at this one site.
inline bool selected_pair(const PairScratch& scratch,const Pair& pair) noexcept {
    if(scratch.size>scratch.claims.size()||pair.x>=width||pair.y>=height||
       unsigned(pair.resource)>unsigned(Resource::water))return false;
    const auto key=2*(std::size_t(pair.y)*width+pair.x)+unsigned(pair.resource);
    const auto first=scratch.claims.begin();
    const auto last=first+scratch.size;
    const auto i=std::lower_bound(first,last,key,
        [](const Claim& claim,std::size_t value) noexcept {
            return claim.key<value;
        });
    if(i==last||i->key!=key||last-i<2)return false;
    auto end=i+1;
    while(end!=last&&end->key==key)++end;
    return std::size_t(end-i)==pair.claimant_count&&
           i->pixel==pair.actor&&(i+1)->pixel==pair.other;
}
// Seed/tick prefix is invariant across all claimants in one snapshot.
// Preserve the exact original three SplitMix64 words and their domains.
inline std::uint64_t pair_rank_prefix(const World& w) noexcept {
    Rng a{w.seed^pair_domain};Rng b{a.next()^w.tick};return b.next();
}
inline std::uint64_t pair_rank_from_prefix(std::uint64_t prefix,std::uint64_t id) noexcept {
    Rng c{prefix^id};return c.next();
}
inline std::uint64_t pair_rank(const World& w,std::uint64_t id) noexcept {
    return pair_rank_from_prefix(pair_rank_prefix(w),id);
}
// Snapshot only. The caller must choose a qualified phase, revalidate
// before executing any action, and determine actual available responses.
// The visitor may decline (e.g. evidence capacity exhausted); no World
// mutation is made here. No simulated interaction is inferred from a pair.
template<class Visit>
inline bool discover_pairs(const World& w,PairScratch& scratch,
                           const founder_policy::Sanctuary* sanctuary,
                           const Visit& visit,bool water_only=false) noexcept {
    static_assert(noexcept(visit(Pair{})),"pair visitor must be noexcept");
    scratch.size=0;
    if(!w.tick||w.descendant_count>w.descendants.size()||
       (sanctuary&&!founder_policy::valid(*sanctuary)))return false;
    const auto rank_prefix=pair_rank_prefix(w);
    std::uint64_t prior=2;
    for(std::size_t i=0;i<w.descendant_count;++i){
        const auto& c=w.descendants[i];
        // The live array is sorted by stable ID. Refuse corrupted identity
        // order instead of scheduling the same Pixel more than once.
        if(c.id<=prior)return false;
        prior=c.id;
        Resource resource{};
        if(!claim(w,c,resource,sanctuary))continue;
        // Do not rank or sort a resource that this phase cannot resolve.
        // Identity validation above still covers every live Pixel.
        if(water_only&&resource!=Resource::water)continue;
        const auto key=2*(std::size_t(c.y)*width+c.x)+unsigned(resource);
        scratch.claims[scratch.size++]={c.id,pair_rank_from_prefix(rank_prefix,c.id),
                                      static_cast<std::uint16_t>(key)};
    }
    const auto first=scratch.claims.begin(),last=first+scratch.size;
    std::sort(first,last,[](const Claim& a,const Claim& b) noexcept {
        if(a.key!=b.key)return a.key<b.key;
        if(a.rank!=b.rank)return a.rank<b.rank;
        return a.pixel<b.pixel;
    });
    for(auto i=first;i!=last;){
        auto end=i+1;
        while(end!=last&&end->key==i->key)++end;
        if(end-i>=2){
            const auto tile=i->key/2;
            const Pair p{i->pixel,(i+1)->pixel,static_cast<Resource>(i->key%2),
                         static_cast<std::uint16_t>(tile%width),
                         static_cast<std::uint16_t>(tile/width),
                         static_cast<std::size_t>(end-i)};
            if(!visit(p))return false;
        }
        i=end;
    }
    return true;
}
}
