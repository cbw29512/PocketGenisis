#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

namespace genesis::technology_knowledge {
// A compile-time-sized word set. Storage grows with the executable registry,
// not the number of planned catalog entries. Padding bits remain observable
// so validators can reject corrupted or unregistered knowledge.
template<std::size_t Bits>
struct Set {
    static_assert(Bits>0);
    static constexpr std::size_t words=(Bits+63)/64;
    std::array<std::uint64_t,words> data{};
    constexpr Set() noexcept=default;
    constexpr Set(std::uint64_t low) noexcept {data[0]=low;}
    static constexpr Set bit(std::size_t id) noexcept {
        Set result;
        if(id<Bits)result.data[id/64]=UINT64_C(1)<<(id%64);
        return result;
    }
    static constexpr Set registered() noexcept {
        Set result;
        for(std::size_t i=0;i<Bits;++i)result.data[i/64]|=UINT64_C(1)<<(i%64);
        return result;
    }
    constexpr explicit operator bool() const noexcept {
        for(auto word:data)if(word)return true;
        return false;
    }
    friend constexpr bool operator==(const Set& a,const Set& b) noexcept {
        for(std::size_t i=0;i<words;++i)if(a.data[i]!=b.data[i])return false;
        return true;
    }
    friend constexpr bool operator!=(const Set& a,const Set& b) noexcept {return !(a==b);}
    constexpr Set& operator|=(const Set& b) noexcept {
        for(std::size_t i=0;i<words;++i)data[i]|=b.data[i];
        return *this;
    }
    friend constexpr Set operator|(Set a,const Set& b) noexcept {return a|=b;}
    friend constexpr Set operator&(Set a,const Set& b) noexcept {
        for(std::size_t i=0;i<words;++i)a.data[i]&=b.data[i];
        return a;
    }
    friend constexpr Set operator~(Set a) noexcept {
        for(auto& word:a.data)word=~word;
        return a;
    }
    constexpr bool valid() const noexcept {return !(*this&~registered());}
};
}
