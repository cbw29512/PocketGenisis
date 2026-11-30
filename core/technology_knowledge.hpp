#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

namespace genesis::knowledge {
// Persistent identity is independent of the build profile or catalog row.
// Zero is reserved. Registry admission (whether an ID is actually supported)
// is a separate responsibility; a container does not grant a capability.
using Id=std::uint32_t;
enum class Insert : std::uint8_t { added,already_known,full,invalid };

// Bounded, deterministic sparse storage candidate. The capacity is explicit
// and is NOT the catalog size. Do not attach a large instance to every Pixel.
// No heap, implicit eviction, or changes when insertion cannot be admitted.
template<std::size_t Capacity> class Book {
    static_assert(Capacity>0,"knowledge book requires positive capacity");
    std::array<Id,Capacity> ids_{};
    std::size_t count_{};
public:
    constexpr std::size_t size() const noexcept {return count_;}
    static constexpr std::size_t capacity() noexcept {return Capacity;}
    constexpr const Id* begin() const noexcept {return ids_.data();}
    constexpr const Id* end() const noexcept {return ids_.data()+count_;}
    bool contains(Id id) const noexcept {
        return id!=0 && std::binary_search(begin(),end(),id);
    }
    Insert insert(Id id) noexcept {
        if(!id) return Insert::invalid;
        auto first=ids_.begin();
        auto last=first+count_;
        auto at=std::lower_bound(first,last,id);
        if(at!=last && *at==id) return Insert::already_known;
        if(count_==Capacity) return Insert::full;
        std::move_backward(at,last,last+1);
        *at=id;
        ++count_;
        return Insert::added;
    }
    // Only a caller authorized to revoke knowledge may invoke this; founders'
    // immortality/retention rules belong to the authoritative transition layer.
    bool erase(Id id) noexcept {
        if(!id) return false;
        auto first=ids_.begin();
        auto last=first+count_;
        auto at=std::lower_bound(first,last,id);
        if(at==last || *at!=id) return false;
        std::move(at+1,last,at);
        ids_[--count_]=0;
        return true;
    }
};
} // namespace genesis::knowledge
