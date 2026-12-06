#pragma once
#include <cstdint>
namespace genesis::livestock_work {
// Actual paid work, not a permanent employment claim.
// Each delta belongs to the same physical transaction.
struct Stocks {
    unsigned herd{},wild{},meat{},source_food{},source_water{},pen_food{},pen_water{},fodder{};
};
struct Receipt {
    std::uint64_t tick{},actor{},community{};
    unsigned level{},source_tile{},pen_tile{},task{},species{},role{};
    Stocks before{},after{};
};
using Sink=void(*)(void*,const Receipt&) noexcept;
inline Sink sink=nullptr;
inline void* context=nullptr;
inline void record(const Receipt& r) noexcept {if(sink)sink(context,r);}
}
