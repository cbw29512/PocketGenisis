#pragma once
#include <cstdint>
namespace genesis::career::position {
// Actual site-owned responsibility, not a full-time job or a preference.
// Building identity is the existing immutable construction start tick.
enum class Event : std::uint8_t { appointed,death,ruin,qualification_lost,absence,worker_missing };
struct Receipt {
    std::uint64_t tick{},pixel_id{},building_id{},since{},assignments{},vacancies{};
    unsigned site_slot{},role_id{};
    Event event{};
};
using Sink=void(*)(void*,const Receipt&) noexcept;
inline Sink sink=nullptr;
inline void* context=nullptr;
inline void record(const Receipt& r) noexcept {if(sink)sink(context,r);}
}
