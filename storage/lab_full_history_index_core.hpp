#pragma once
#include "lab_full_history_segment.hpp"
#include <array>
#include <utility>
namespace genesis::storage::lab_full_history {
template<class Backend> class BasicDiskIndex {
    Backend backend_;
    bool poisoned_{};
    void require_live() const {if(poisoned_)throw std::runtime_error("history scratch replay required");}
    std::uint64_t seed_{},count_{},next_id_{},profile_identity_{};
    std::uint64_t fingerprint_{UINT64_C(14695981039346656037)};
    DeathRecord last_{};
    mutable DeathRecord lookup_{};
    std::array<std::uint64_t,death_cause_count> causes_{};
    std::uint64_t dead_food_{},dead_water_{};
    explicit BasicDiskIndex(Backend backend):backend_(std::move(backend)){}

    void hash_record(const DeathRecord& death) {
        Writer row;
        lab_biology::death_fields(row,death);
        for(const auto byte:row.bytes) {
            fingerprint_^=byte;
            fingerprint_*=UINT64_C(1099511628211);
        }
    }
    void save_prefix_state() {
        backend_.write_prefix(count_,fingerprint_,causes_);
    }
public:
    BasicDiskIndex(const BasicDiskIndex&)=delete;
    BasicDiskIndex& operator=(const BasicDiskIndex&)=delete;
    BasicDiskIndex(BasicDiskIndex&&)=default;
    BasicDiskIndex& operator=(BasicDiskIndex&&)=default;

    static BasicDiskIndex load(Backend backend,std::uint64_t seed,
                          std::uint64_t prefix,std::uint64_t next_id,
                          std::uint64_t profile_identity) {
        if(!profile_identity||next_id<3||prefix>next_id-3||
           next_id-3-prefix>history_capacity)
            throw std::runtime_error("invalid full-lab history prefix bounds");
        BasicDiskIndex index(std::move(backend));
        index.seed_=seed;index.next_id_=next_id;index.profile_identity_=profile_identity;
        index.backend_.initialize(next_id);
        index.save_prefix_state();
        while(index.count_<prefix) {
            auto segment=index.backend_.load_segment(seed,index.count_,profile_identity);
            if(segment.records.size()>prefix-index.count_)
                throw std::runtime_error("full-lab history crosses committed prefix");
            index.append_impl(segment,true);
        }
        if(index.count_!=prefix)throw std::runtime_error("incomplete full-lab history prefix");
        return index;
    }

    void extend(std::uint64_t next_id) {
        require_live();
        if(next_id<next_id_||next_id<3||next_id-3<count_||
           next_id-3-count_>history_capacity)
            throw std::runtime_error("full-lab history identity bound is invalid");
        if(next_id==next_id_)return;
        try{backend_.extend(next_id);}catch(...){poisoned_=true;throw;}
        next_id_=next_id;
    }

    void append(const Segment& segment) {append_impl(segment,false);}
private:
    void append_impl(const Segment& segment,bool verified_from_backend) {
        require_live();
        if(segment.seed!=seed_||segment.profile_identity!=profile_identity_||
           segment.first!=count_||!valid_segment(segment))
            throw std::runtime_error("foreign or non-contiguous full-lab history append");
        auto previous=last_;
        auto food=dead_food_,water=dead_water_;
        for(const auto& death:segment.records) {
            const auto& carried=death.citizen.carried;
            if(carried.food>UINT64_MAX-food||carried.water>UINT64_MAX-water)
                throw std::runtime_error("full-lab archived supplies overflow");
            food+=carried.food;water+=carried.water;
            if(death.citizen.id>=next_id_||
               (count_&&(death.death_tick<previous.death_tick||
                (death.death_tick==previous.death_tick&&death.citizen.id<=previous.citizen.id))))
                throw std::runtime_error("full-lab history chronology or identity conflict");
            DeathRecord duplicate{};
            if(backend_.read_row(death.citizen.id,duplicate))
                throw std::runtime_error("duplicate full-lab historical identity");
            previous=death;
        }
        if(!verified_from_backend)backend_.admit_segment(segment);
        try {
            for(const auto& death:segment.records)backend_.write_row(death);
            for(const auto& death:segment.records) {
                const auto cause=static_cast<unsigned>(death.cause);
                if(cause<1||cause>causes_.size()||
                   causes_[cause-1]==std::numeric_limits<std::uint64_t>::max()||
                   count_==std::numeric_limits<std::uint64_t>::max())
                    throw std::runtime_error("full-lab history counter overflow");
                hash_record(death);
                ++causes_[cause-1];
                last_=death;++count_;
            }
            dead_food_=food;dead_water_=water;
            save_prefix_state();
        }catch(...){poisoned_=true;throw;}
    }

public:
    const Backend& backend() const noexcept{return backend_;}
    bool matches_prefix(std::uint64_t count,std::uint64_t fingerprint,
                        const std::array<std::uint64_t,death_cause_count>& causes) const noexcept {
        if(poisoned_||count>count_)return false;
        // Existing checkpoint callers require noexcept: any unreadable or
        // corrupt derived index must reject the checkpoint, not terminate.
        try{return backend_.read_prefix(count,fingerprint,causes);}
        catch(...){return false;}
    }
    std::uint64_t seed() const noexcept{return seed_;}
    std::uint64_t count() const noexcept{return count_;}
    std::uint64_t next_id() const noexcept{return next_id_;}
    std::uint64_t profile_identity() const noexcept{return profile_identity_;}
    std::uint64_t fingerprint() const noexcept{return fingerprint_;}
    const std::array<std::uint64_t,death_cause_count>& causes() const noexcept{return causes_;}
    const DeathRecord* last() const noexcept{return count_?&last_:nullptr;}
    std::uint64_t dead_food() const noexcept{return dead_food_;}
    std::uint64_t dead_water() const noexcept{return dead_water_;}

    const DeathRecord* find(std::uint64_t id) const {
        require_live();
        if(id<3||id>=next_id_)return nullptr;
        return backend_.read_row(id,lookup_)?&lookup_:nullptr;
    }
    template<class Visit> bool visit(const Visit& visitor) const {
        require_live();
        if(next_id_<3||count_>next_id_-3)throw std::runtime_error("history ID range mismatch");
        std::uint64_t visited=0;
        for(std::uint64_t id=3;id<next_id_;++id){
            DeathRecord row{};
            if(!backend_.read_row(id,row))continue;
            if(visited==count_)throw std::runtime_error("unexpected history scratch row");
            ++visited;
            if(!visitor(row))return false;
        }
        if(visited!=count_)throw std::runtime_error("history scratch count mismatch");
        return true;
    }
};
}
