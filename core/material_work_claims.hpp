#pragma once
#include "raw_hide_store.hpp"
namespace genesis::material_work {
// One worker per category per local site. Independent sites can progress
// concurrently. The existing stock capacity bounds scratch; commits still
// recheck actual inputs, expiry, capacity and paid-time eligibility.
inline constexpr unsigned batch_version=1;
inline constexpr unsigned work_slots=hides::slots;
struct Claim {std::uint64_t actor{},recipient{};unsigned tile{};};
template<unsigned Capacity=work_slots> struct LocalClaims {
    std::array<Claim,Capacity> entries{};
    unsigned count{};
    bool room(unsigned tile) const noexcept {
        if(count>=entries.size())return false;
        for(unsigned i=0;i<count;++i)if(entries[i].tile==tile)return false;
        return true;
    }
    bool contains(std::uint64_t actor) const noexcept {
        for(unsigned i=0;i<count;++i)if(entries[i].actor==actor)return true;
        return false;
    }
    bool add(unsigned tile,std::uint64_t actor,std::uint64_t recipient=0) noexcept {
        if(!actor||!room(tile))return false;
        for(unsigned i=0;i<count;++i)
            if(entries[i].actor==actor||(recipient&&entries[i].recipient==recipient))return false;
        entries[count++]={actor,recipient,tile};return true;
    }
};
using Claims=LocalClaims<>;
}
