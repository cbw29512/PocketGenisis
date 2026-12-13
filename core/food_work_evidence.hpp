#pragma once
#include <cstdint>

namespace genesis::food_work {
// Completed food transactions only. Cooking is a survival/care service,
// not a permanent occupation or a second work action.
inline constexpr unsigned site_evidence_version=1;
enum class Task : std::uint8_t { deposit, start_drying, cook };
struct Stocks {
    unsigned food{},balance{},pending{},fuel{},hunger{};
};
struct Receipt {
    std::uint64_t tick{},actor{},recipient{},community{};
    unsigned level{},source_tile{},workplace_tile{},role{};
    Task task{};
    Stocks before{},after{};
    // Distinguish the paid workplace from the receiving reserve. A dry
    // batch spends fuel at a campfire but belongs to a particular store.
    std::uint64_t workplace_building{},reserve_building{};
    unsigned reserve_tile{};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    std::uint64_t fresh_expiry{},dried_expiry{};
    unsigned cooking_credit_before{},cooking_credit_after{};
#endif
};
using Sink=void(*)(void*,const Receipt&) noexcept;
inline Sink sink=nullptr;
inline void* context=nullptr;
inline void record(const Receipt& r) noexcept {if(sink)sink(context,r);}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
// One actual reserve meal, including dependent care. Its effective tick
// is the next clock value because survival precedes advance_clock().
inline constexpr unsigned portable_delivery_version=1;
struct Delivery {
    std::uint64_t tick{},actor{},recipient{},community{},expiry{},gathered_total{};
    unsigned source_tile{},recipient_tile{},level{},food_before{},food_after{};
};
using DeliverySink=void(*)(void*,const Delivery&) noexcept;
inline DeliverySink delivery_sink=nullptr;
inline void* delivery_context=nullptr;
inline void record(const Delivery& r) noexcept {if(delivery_sink)delivery_sink(delivery_context,r);}
inline constexpr unsigned animal_tracking_version=1;
struct Track {
    std::uint64_t tick{},actor{},recipient{},community{},before_expiry{},expiry{};
    unsigned source_tile{},recipient_tile{},level{},species{},count{},before_tile_plus_one{};
};
using TrackSink=void(*)(void*,const Track&) noexcept;
inline TrackSink tracking_sink=nullptr;
inline void* tracking_context=nullptr;
inline void record(const Track& r) noexcept {if(tracking_sink)tracking_sink(tracking_context,r);}
struct Withdrawal {
    std::uint64_t tick{},store{},recipient{},provider{},total{};
    unsigned store_tile{},source_tile{},recipient_tile{},before{},after{};
    // Zero is an actual consumed meal. Nonzero is a transferred portable
    // portion retaining its original store deadline, not need relief.
    std::uint64_t ration_expiry{};
};
using WithdrawalSink=void(*)(void*,const Withdrawal&) noexcept;
inline WithdrawalSink withdrawal_sink=nullptr;
inline void* withdrawal_context=nullptr;
inline void record(const Withdrawal& r) noexcept {
    if(withdrawal_sink)withdrawal_sink(withdrawal_context,r);
}
#endif
}
