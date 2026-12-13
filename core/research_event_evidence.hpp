#pragma once
#include <cstdint>
#include "technology_id.hpp"
namespace genesis::discovery {
// Diagnostic-only receipt. A zero threshold with admitted=false is not a
// zero-probability annual attempt. The scheduler may draw before admission.
enum class EventKind : std::uint8_t;
struct ResearchReceipt {
    std::uint64_t tick{},actor{},community{};
    EventKind kind{};
    TechId tech{};
    unsigned work{};
    bool drawn{},admitted{};
    std::uint32_t roll{},winning_faces{},contributors{};
    std::int32_t baseline_bp{},complexity_bp{};
    unsigned level_before{},level_after{};
    std::uint64_t teacher_id{};
    std::uint32_t eligible_population{};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    unsigned teacher_level{},teaching_credit_before{},teaching_credit_after{},teaching_interval{};
#endif
};
using ResearchSink=void(*)(void*,const ResearchReceipt&) noexcept;
inline ResearchSink research_sink=nullptr;
inline void* research_context=nullptr;
inline void observe_research(const ResearchReceipt& receipt) noexcept {
    if(research_sink)research_sink(research_context,receipt);
}
}
