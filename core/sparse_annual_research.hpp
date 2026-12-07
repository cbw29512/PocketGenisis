#pragma once
#include "annual_research.hpp"
#include "technology_id.hpp"
#include <algorithm>
#include <exception>
#include <vector>

namespace genesis::discovery {
// One sorted record per admitted community/technology. Reads never allocate.
// A zero retained level is NOT permission to discard attempts or exposure.
template<std::size_t Count>
class SparseAnnualBook {
public:
    struct Entry {TechId id{};annual_research::AnnualState state{};};
private:
    std::vector<Entry> entries_;
    inline static const annual_research::AnnualState empty_{};
    auto lower(TechId id) noexcept {
        return std::lower_bound(entries_.begin(),entries_.end(),id,
            [](const Entry& e,TechId key){return e.id<key;});
    }
    auto lower(TechId id) const noexcept {
        return std::lower_bound(entries_.begin(),entries_.end(),id,
            [](const Entry& e,TechId key){return e.id<key;});
    }
public:
    static_assert(Count>0&&Count<=std::numeric_limits<TechId>::max());
    const auto& entries() const noexcept {return entries_;}
    std::size_t size() const noexcept {return entries_.size();}
    const annual_research::AnnualState& operator[](unsigned id) const noexcept {
        if(id>=Count)return empty_;
        const auto at=lower(static_cast<TechId>(id));
        return at!=entries_.end()&&at->id==id?at->state:empty_;
    }
    annual_research::AnnualState* find(unsigned id) noexcept {
        if(id>=Count)return nullptr;
        const auto at=lower(static_cast<TechId>(id));
        return at!=entries_.end()&&at->id==id?&at->state:nullptr;
    }
    const annual_research::AnnualState* find(unsigned id) const noexcept {
        if(id>=Count)return nullptr;
        const auto at=lower(static_cast<TechId>(id));
        return at!=entries_.end()&&at->id==id?&at->state:nullptr;
    }
    annual_research::AnnualState* ensure(unsigned id) noexcept {
        if(id>=Count)return nullptr;
        auto at=lower(static_cast<TechId>(id));
        if(at!=entries_.end()&&at->id==id)return &at->state;
        // Allocation failure is reported to the actual transaction owner;
        // never substitute a mutable shared zero or terminate a noexcept tick.
        try {
            return &entries_.insert(at,Entry{static_cast<TechId>(id),{}})->state;
        }catch(const std::exception&){return nullptr;}
    }
    bool valid() const noexcept {
        if(entries_.size()>Count)return false;
        for(std::size_t i=0;i<entries_.size();++i)
            if(entries_[i].id>=Count||(i&&entries_[i-1].id>=entries_[i].id))return false;
        return true;
    }
    // Existing aggregate readers see materialized AnnualState records only.
    struct Iterator {
        typename std::vector<Entry>::const_iterator at;
        const annual_research::AnnualState& operator*() const noexcept {return at->state;}
        Iterator& operator++() noexcept {++at;return *this;}
        bool operator!=(const Iterator& other) const noexcept {return at!=other.at;}
    };
    Iterator begin() const noexcept {return {entries_.begin()};}
    Iterator end() const noexcept {return {entries_.end()};}
};
}
