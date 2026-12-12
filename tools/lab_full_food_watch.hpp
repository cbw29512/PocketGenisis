#pragma once
#include "../core/food_batch_ledger.hpp"
#include <array>
#include <cstdint>
namespace genesis::lab::full_engine {
struct FoodWatch {
    struct Lot {std::uint64_t expiry{};std::uint8_t kind{};};
    std::array<Lot,storage::batches::slots*2> known{};
    unsigned known_count{};
    std::uint64_t fresh_deposited{},dried_completed{},fresh_spoiled{},dried_spoiled{},unknown_spoiled{};
    std::uint64_t fresh_withdrawn{},dried_withdrawn{};
    std::uint8_t take(std::uint64_t expiry){
        for(unsigned i=0;i<known_count;++i)if(known[i].expiry==expiry){
            const auto kind=known[i].kind;known[i]=known[--known_count];known[known_count]={};return kind;
        }
        return 0;
    }
    void remember(std::uint64_t expiry,std::uint8_t kind){
        if(known_count<known.size())known[known_count++]={expiry,kind};
    }
    static constexpr bool fresh_duration(std::uint64_t duration) noexcept {
        if(duration==storage::batches::fresh_life)return true;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        for(unsigned level=1;level<=5;++level)
            if(duration==storage::batches::unified_fresh_life(level))return true;
#elif defined(PG_LAB_STORAGE_PRESERVATION_EXPERIMENT)
        // Admit only lifetimes produced by the engine, not every tick in the range.
        for(unsigned level=1;level<=5;++level)
            if(duration==storage::batches::improved_fresh_life(level))return true;
#endif
        return false;
    }
    void account(const storage::batches::Ledger& before,const storage::batches::Ledger& after,std::uint64_t tick,std::uint64_t paid_drying_expiry=0){
        unsigned i=0,j=0;
        while(i<after.count||j<before.count){
            if(i<after.count&&j<before.count&&after.expiry[i]==before.expiry[j]){++i;++j;continue;}
            if(j>=before.count||(i<after.count&&after.expiry[i]<before.expiry[j])){
                const auto expiry=after.expiry[i++];
                const auto remain=expiry>tick?expiry-tick:0;
                std::uint8_t kind=0;
                if(fresh_duration(remain)){kind=1;++fresh_deposited;}
                else if((paid_drying_expiry&&expiry==paid_drying_expiry)||remain==storage::batches::dried_life){kind=2;++dried_completed;}
                remember(expiry,kind);
            }else{
                const auto expiry=before.expiry[j++];
                const auto kind=take(expiry);
                if(expiry<=tick){if(kind==1)++fresh_spoiled;else if(kind==2)++dried_spoiled;else ++unknown_spoiled;}
                else if(kind==1)++fresh_withdrawn;else if(kind==2)++dried_withdrawn;
            }
        }
    }
};
}
