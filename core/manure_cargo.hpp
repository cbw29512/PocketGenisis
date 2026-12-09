#pragma once
#include "world.hpp"
#include <array>
#include <cstdint>
namespace genesis::manure::cargo {
// One possible load per living mortal, independent of the reserve's
// current stock. Retain the existing four-unit per-person carry limit.
inline constexpr unsigned slots=static_cast<unsigned>(descendant_capacity),version=2;
static_assert(slots<=UINT16_MAX);
struct Load {std::uint64_t actor{};std::uint8_t units{};};
struct Book {std::array<Load,slots> loads{};std::uint16_t count{};};
inline unsigned index(const Book& b,std::uint64_t actor) noexcept {
    if(b.count>slots)return slots;
    unsigned first=0,last=b.count;
    while(first<last){
        const auto mid=first+(last-first)/2;
        if(b.loads[mid].actor<actor)first=mid+1;
        else last=mid;
    }
    return first<b.count&&b.loads[first].actor==actor?first:slots;
}
inline unsigned held(const Book& b,std::uint64_t actor) noexcept {
    const auto i=index(b,actor);return i<slots?b.loads[i].units:0;
}
inline unsigned total(const Book& b) noexcept {
    unsigned n=0;for(unsigned i=0;i<b.count&&i<slots;++i)n+=b.loads[i].units;
    return n;
}
inline bool valid(const Book& b,unsigned limit) noexcept {
    if(b.count>slots)return false;
    for(unsigned i=0;i<slots;++i){
        const auto& l=b.loads[i];
        if(i<b.count){
            if(l.actor<3||!l.units||l.units>limit||(i&&b.loads[i-1].actor>=l.actor))return false;
        }else if(l.actor||l.units)return false;
    }
    return true;
}
inline bool add(Book& b,std::uint64_t actor,unsigned units,unsigned limit) noexcept {
    if(b.count>=slots||actor<3||!units||units>limit||held(b,actor))return false;
    unsigned i=b.count;
    while(i&&b.loads[i-1].actor>actor){b.loads[i]=b.loads[i-1];--i;}
    b.loads[i]={actor,static_cast<std::uint8_t>(units)};++b.count;return true;
}
inline void erase(Book& b,unsigned i) noexcept {
    for(unsigned j=i+1;j<b.count;++j)b.loads[j-1]=b.loads[j];
    b.loads[--b.count]={};
}
inline bool spend(Book& b,std::uint64_t actor) noexcept {
    const auto i=index(b,actor);if(i>=slots||!b.loads[i].units)return false;
    if(!--b.loads[i].units)erase(b,i);
    return true;
}
}
