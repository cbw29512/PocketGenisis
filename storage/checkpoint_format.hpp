#pragma once
#include <cstdint>
#include <cstddef>
namespace genesis::storage {
inline constexpr std::uint32_t checkpoint_magic=0x50434750; // PGCP in little endian
inline constexpr std::uint16_t checkpoint_version=1, checkpoint_rules=17;
inline constexpr std::size_t checkpoint_limit=128*1024;
}
