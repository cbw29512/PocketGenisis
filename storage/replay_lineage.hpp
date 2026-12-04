#pragma once
#include "history_validation.hpp"
#include <algorithm>
#include <stdexcept>
#include <vector>

namespace genesis::storage {
// Short-lived cache for one closed replay transaction. It is not persisted or
// exposed as a substitute for full checkpoint validation.
class ReplayLineage {
    std::uint64_t seed_{},count_{},first_new_id_{};
    DeathRecord last_{};
    std::vector<DeathRecord> references_;
    std::array<std::uint64_t,history_capacity> resident_ids_{};
    std::size_t resident_count_{};
    ReplayLineage()=default;
    template<class Index> static ReplayLineage build_cache(const World& w,const Index& history) {
        if(w.descendant_count>descendant_capacity||w.archive_count>history_capacity||
           w.descendant_count+w.archive_count>history_capacity)
            throw std::runtime_error("replay lineage resident cache capacity");
        ReplayLineage cache;
        cache.seed_=w.seed;cache.count_=history.count();cache.first_new_id_=w.next_citizen_id;
        if(const auto* last=history.last())cache.last_=*last;
        auto remember=[&](const Citizen& c) {
            cache.resident_ids_[cache.resident_count_++]=c.id;
            for(auto id:{c.parent1,c.parent2,c.guardian_id}) {
                if(id<3||cache.find(id))continue;
                if(const auto* d=history.find(id)) {
                    if(cache.references_.size()>=3*history_capacity)
                        throw std::runtime_error("replay lineage cache capacity");
                    const auto pos=std::lower_bound(cache.references_.begin(),cache.references_.end(),id,
                        [](const DeathRecord& row,std::uint64_t key){return row.citizen.id<key;});
                    cache.references_.insert(pos,*d);
                }
            }
        };
        for(std::size_t i=0;i<w.descendant_count;++i)remember(w.descendants[i]);
        for(std::size_t i=0;i<w.archive_count;++i)remember(w.archive[i].citizen);
        std::sort(cache.resident_ids_.begin(),cache.resident_ids_.begin()+cache.resident_count_);
        return cache;
    }
public:
    template<class Index> static ReplayLineage build(const World& w,const Index& history) {
        if(!valid_history_view(w,history))throw std::runtime_error("invalid replay origin");
        return build_cache(w,history);
    }
    // Use only after the full archive checkpoint decoder has validated the
    // complete external prefix and resident world.
    template<class Index> static ReplayLineage build_verified(const World& w,const Index& history) {
        if(w.seed!=history.seed()||w.next_citizen_id<3||
           w.descendant_count>descendant_capacity||w.archive_count>history_capacity||
           w.descendant_count+w.archive_count>history_capacity||
           history.count()>w.next_citizen_id-3||
           w.next_citizen_id-3-history.count()!=w.descendant_count+w.archive_count)
            throw std::runtime_error("unverified replay lineage checkpoint context");
        return build_cache(w,history);
    }

    // Refresh only the bounded resident dependency set after a history
    // retirement. Never rescan the lifetime prefix during normal advancement.
    template<class Index> void refresh(const World& w,const Index& history) {
        if(history.seed()!=seed_||history.count()<count_||
           w.descendant_count>descendant_capacity||w.archive_count>history_capacity||
           w.descendant_count+w.archive_count>history_capacity)
            throw std::runtime_error("invalid replay lineage refresh context");
        ResidentDeaths resident;
        if(!resident.build(w))throw std::runtime_error("invalid resident death index");
        resident_count_=0;
        std::vector<std::uint64_t> needed;
        auto remember=[&](const Citizen& c) {
            resident_ids_[resident_count_++]=c.id;
            for(const auto id:{c.parent1,c.parent2,c.guardian_id}) {
                if(id<3||live_citizen(w,id)||resident.find(w,id))continue;
                needed.push_back(id);
            }
        };
        for(std::size_t i=0;i<w.descendant_count;++i)remember(w.descendants[i]);
        for(std::size_t i=0;i<w.archive_count;++i)remember(w.archive[i].citizen);
        std::sort(resident_ids_.begin(),resident_ids_.begin()+resident_count_);
        for(std::size_t i=1;i<resident_count_;++i)
            if(resident_ids_[i-1]==resident_ids_[i])
                throw std::runtime_error("duplicate resident identity during lineage refresh");
        std::sort(needed.begin(),needed.end());
        needed.erase(std::unique(needed.begin(),needed.end()),needed.end());
        if(needed.size()>3*history_capacity)
            throw std::runtime_error("replay lineage reference capacity");
        std::vector<DeathRecord> references;
        references.reserve(needed.size());
        for(const auto id:needed) {
            const auto* death=history.find(id);
            if(!death)throw std::runtime_error("missing external ancestor during lineage refresh");
            references.push_back(*death);
        }
        references_.swap(references);
        count_=history.count();
        first_new_id_=w.next_citizen_id;
        last_={};
        if(const auto* latest=history.last())last_=*latest;
        if(!valid_resident_history(w,*this))
            throw std::runtime_error("refreshed replay lineage failed resident validation");
    }

    std::uint64_t seed() const noexcept{return seed_;}
    std::uint64_t count() const noexcept{return count_;}
    const DeathRecord* last() const noexcept{return count_?&last_:nullptr;}
    std::size_t reference_count() const noexcept{return references_.size();}
    const DeathRecord* find(std::uint64_t id) const noexcept {
        const auto pos=std::lower_bound(references_.begin(),references_.end(),id,
            [](const DeathRecord& row,std::uint64_t key){return row.citizen.id<key;});
        return pos!=references_.end()&&pos->citizen.id==id?&*pos:nullptr;
    }
    // Only the trusted closed full-lab tick loop may use this inexpensive
    // counter check. It cannot detect an ID substitution or bad ancestry.
    bool trusted_tick_counts(const World& w) const noexcept {
        if(w.seed!=seed_||w.next_citizen_id<first_new_id_||w.next_citizen_id<3||
           count_>w.next_citizen_id-3||w.descendant_count>descendant_capacity||
           w.archive_count>history_capacity||
           w.descendant_count+w.archive_count>history_capacity)return false;
        return w.next_citizen_id-3-count_==w.descendant_count+w.archive_count;
    }
    // Preserve the original strict replay API for all existing callers.
    bool valid(const World& w) const noexcept{return validate_full(w);}
    bool operator()(const World& w) const noexcept{return valid(w);}
    bool validate_full(const World& w) const noexcept {
        if(!trusted_tick_counts(w)||resident_count_>history_capacity)return false;
        const auto allowed=[&](std::uint64_t id) {
            return id>=first_new_id_||(id>=3&&std::binary_search(resident_ids_.begin(),
                resident_ids_.begin()+resident_count_,id));
        };
        for(std::size_t i=0;i<w.descendant_count;++i)
            if(!allowed(w.descendants[i].id))return false;
        for(std::size_t i=0;i<w.archive_count;++i)
            if(!allowed(w.archive[i].citizen.id))return false;
        return valid_resident_history(w,*this);
    }
};
} // namespace genesis::storage
