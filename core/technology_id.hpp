#pragma once
#include <cstdint>
namespace genesis::discovery {
// Legacy device IDs and wire bytes remain unchanged. The host word-set
// experiment reserves a full 16-bit namespace, not a new technology catalog.
#ifdef PG_LAB_WORD_KNOWLEDGE_EXPERIMENT
using TechId=std::uint16_t;
#else
using TechId=std::uint8_t;
#endif
}
