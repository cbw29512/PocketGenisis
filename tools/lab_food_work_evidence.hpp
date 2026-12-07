#pragma once
#include "../core/cooking.hpp"
#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>

namespace genesis::lab {
class FoodWorkEvidence {
    // Cooking can occur for many recipients in one tick. Size from actual
    // population capacity, not the small single-project transaction buffer.
    static constexpr std::size_t capacity=2*live_capacity+2;
    std::unique_ptr<food_work::Receipt[]> pending_=std::make_unique<food_work::Receipt[]>(capacity);
    std::size_t size_{};
    bool overflow_{};
    std::ofstream out_;
    static void collect(void* context,const food_work::Receipt& receipt) noexcept {
        auto& self=*static_cast<FoodWorkEvidence*>(context);
        if(self.size_==capacity){self.overflow_=true;return;}
        self.pending_[self.size_++]=receipt;
    }
    static const char* validate(const food_work::Receipt& r){
        using T=food_work::Task;
        const auto& a=r.before;const auto& b=r.after;
        const auto expected=[&](career::registry::Role role) noexcept {
            return r.actor>=3?unsigned(role):0u;
        };
        switch(r.task){
        case T::deposit:
            if(!r.recipient&&r.role==expected(career::registry::Role::storekeeper)&&
               a.food==b.food+1&&b.balance==a.balance+1&&a.pending==b.pending&&a.fuel==b.fuel)
                return "deposit";
            break;
        case T::start_drying:
            if(!r.recipient&&r.role==expected(career::registry::Role::food_preserver)&&
               a.food==b.food+1&&a.fuel==b.fuel+1&&!a.pending&&b.pending==1&&a.balance==b.balance)
                return "start_drying";
            break;
        case T::cook:
            if(r.recipient&&!r.role&&a.fuel==b.fuel+1&&a.hunger>b.hunger&&
               a.hunger-b.hunger<=cooking::bonus)return "cook";
            break;
        }
        throw std::runtime_error("invalid food work conservation");
    }
    void stocks(const food_work::Stocks& s){
        out_<<','<<s.food<<','<<s.balance<<','<<s.pending<<','<<s.fuel<<','<<s.hunger;
    }
public:
    explicit FoodWorkEvidence(const std::string& prefix):out_(prefix+".food-work.csv"){
        if(food_work::sink)throw std::runtime_error("food work observer already installed");
        out_.exceptions(std::ios::badbit|std::ios::failbit);
        out_<<"tick,actor_id,recipient_id,community_id,retained_level,source_tile,workplace_tile,role_id,task";
        for(const char* label:{"before","after"})
            for(const char* field:{"food","balance","pending","fuel","hunger"})out_<<','<<field<<'_'<<label;
        out_<<'\n';
        food_work::context=this;food_work::sink=collect;
    }
    FoodWorkEvidence(const FoodWorkEvidence&)=delete;
    FoodWorkEvidence& operator=(const FoodWorkEvidence&)=delete;
    ~FoodWorkEvidence(){food_work::context=nullptr;food_work::sink=nullptr;}
    void drain(){
        if(overflow_)throw std::runtime_error("food work evidence overflow");
        for(std::size_t i=0;i<size_;++i){
            const auto& r=pending_[i];
            if(!r.actor||r.level>5||(r.level&&!r.community)||
               r.source_tile>=std::size_t(width)*height||r.workplace_tile>=std::size_t(width)*height)
                throw std::runtime_error("invalid food work identity");
            out_<<r.tick<<','<<r.actor<<','<<r.recipient<<','<<r.community<<','<<r.level
                <<','<<r.source_tile<<','<<r.workplace_tile<<','<<r.role<<','<<validate(r);
            stocks(r.before);stocks(r.after);out_<<'\n';
        }
        size_=0;
    }
    void flush(){drain();out_.flush();}
};
}
