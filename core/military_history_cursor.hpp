#pragma once
#include <cstdint>

namespace genesis::military::history_cursor {
// Count and length-framed digest of an immutable lifetime prefix.
// The host replays its payloads before accepting an external checkpoint.
inline constexpr std::uint64_t initial=UINT64_C(14695981039346656037);
struct Cursor {std::uint64_t count{},hash{initial};};
inline bool valid(const Cursor& p) noexcept {return p.count||p.hash==initial;}
inline bool same(const Cursor& a,const Cursor& b) noexcept {
    return a.count==b.count&&a.hash==b.hash;
}
}
