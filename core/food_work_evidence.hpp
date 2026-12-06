#pragma once
#include <cstdint>

namespace genesis::food_work {
// Completed food transactions only. Cooking is a survival/care service,
// not a permanent occupation or a second work action.
enum class Task : std::uint8_t { deposit, start_drying, cook };
struct Stocks {
    unsigned food{},balance{},pending{},fuel{},hunger{};
};
struct Receipt {
    std::uint64_t tick{},actor{},recipient{},community{};
    unsigned level{},source_tile{},workplace_tile{},role{};
    Task task{};
    Stocks before{},after{};
};
using Sink=void(*)(void*,const Receipt&) noexcept;
inline Sink sink=nullptr;
inline void* context=nullptr;
inline void record(const Receipt& r) noexcept {if(sink)sink(context,r);}
}
