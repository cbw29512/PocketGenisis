#pragma once
#include "technology_effects.hpp"
#ifdef PG_LAB_TECHNOLOGY_EVIDENCE
namespace genesis::technology_effects {
// Receipt from the actual deterministic construction transaction.
// No hypothetical probability or additional random draw is recorded.
struct ToolReceipt {
    std::uint64_t tick{},actor{},community{};
    unsigned tile{},level{},work_before{},work_after{},stone_before{},stone_after{};
    unsigned durability_before{},durability_after{};
    bool knowledge{};
};
using ToolSink=void(*)(void*,const ToolReceipt&) noexcept;
inline ToolSink tool_sink=nullptr;
inline void* tool_context=nullptr;
}
#endif
