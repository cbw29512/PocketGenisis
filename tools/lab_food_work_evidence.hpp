#pragma once
#include "lab_evidence_file.hpp"
#include "../core/cooking.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "../core/wildlife.hpp"
#include "../core/cooperative_hunting.hpp"
#include "../core/seasonal_observation.hpp"
#include "../core/migration_routes.hpp"
#endif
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
    EvidenceFile out_;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    std::unique_ptr<food_work::Withdrawal[]> withdrawals_=std::make_unique<food_work::Withdrawal[]>(capacity);
    std::size_t withdrawals_count_{};
    EvidenceFile withdrawals_out_;
    std::unique_ptr<food_work::Delivery[]> deliveries_=std::make_unique<food_work::Delivery[]>(capacity);
    std::size_t delivery_count_{};
    EvidenceFile deliveries_out_;
    std::unique_ptr<food_work::Track[]> tracks_=std::make_unique<food_work::Track[]>(capacity);
    std::size_t track_count_{};
    EvidenceFile tracks_out_;
    std::unique_ptr<cooperative_hunting::Receipt[]> hunts_=std::make_unique<cooperative_hunting::Receipt[]>(capacity);
    std::size_t hunt_count_{};
    EvidenceFile hunts_out_;
    std::array<seasonal_observation::Receipt,construction::store_count> seasons_{};
    unsigned season_count_{};
    EvidenceFile seasons_out_;
    std::unique_ptr<migration_routes::Receipt[]> routes_=std::make_unique<migration_routes::Receipt[]>(capacity);
    std::size_t route_count_{};
    EvidenceFile routes_out_;
    static void collect_route(void* context,const migration_routes::Receipt& r) noexcept {
        auto& self=*static_cast<FoodWorkEvidence*>(context);
        if(self.route_count_>=capacity){self.overflow_=true;return;}
        self.routes_[self.route_count_++]=r;
    }
    static void collect_season(void* context,const seasonal_observation::Receipt& r) noexcept {
        auto& self=*static_cast<FoodWorkEvidence*>(context);
        if(self.season_count_>=self.seasons_.size()){self.overflow_=true;return;}
        self.seasons_[self.season_count_++]=r;
    }
    static void collect_hunt(void* context,const cooperative_hunting::Receipt& r) noexcept {
        auto& self=*static_cast<FoodWorkEvidence*>(context);
        if(self.hunt_count_>=capacity){self.overflow_=true;return;}
        self.hunts_[self.hunt_count_++]=r;
    }
    static void collect_track(void* context,const food_work::Track& r) noexcept {
        auto& self=*static_cast<FoodWorkEvidence*>(context);
        if(self.track_count_>=capacity){self.overflow_=true;return;}
        self.tracks_[self.track_count_++]=r;
    }
    static void collect_delivery(void* context,const food_work::Delivery& r) noexcept {
        auto& self=*static_cast<FoodWorkEvidence*>(context);
        if(self.delivery_count_>=capacity){self.overflow_=true;return;}
        self.deliveries_[self.delivery_count_++]=r;
    }
    static void collect_withdrawal(void* context,const food_work::Withdrawal& r) noexcept {
        auto& self=*static_cast<FoodWorkEvidence*>(context);
        if(self.withdrawals_count_>=capacity){self.overflow_=true;return;}
        self.withdrawals_[self.withdrawals_count_++]=r;
    }
#endif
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
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
               a.hunger-b.hunger<=cooking::bonus+1)return "cook";
#else
               a.hunger-b.hunger<=cooking::bonus)return "cook";
#endif
            break;
        }
        throw std::runtime_error("invalid food work conservation");
    }
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    static bool local(unsigned a,unsigned b) noexcept {
        return a<std::size_t(width)*height&&b<std::size_t(width)*height&&
            std::abs(int(a%width)-int(b%width))+std::abs(int(a/width)-int(b/width))<=1;
    }
    static void validate_sites(const food_work::Receipt& r){
        using T=food_work::Task;
        if(r.task==T::deposit){
            const auto duration=storage::batches::unified_fresh_life(r.level);
            if(!storage::batches::room_in_time(r.tick,duration)||r.fresh_expiry!=r.tick+duration)
                throw std::runtime_error("invalid paid food preservation deadline");
        }else if(r.fresh_expiry)throw std::runtime_error("non-deposit fresh deadline");
        if(r.task==T::start_drying){
            const auto duration=storage::batches::drying_time+storage::batches::unified_dried_life(r.level);
            if(!storage::batches::room_in_time(r.tick,duration)||r.dried_expiry!=r.tick+duration)
                throw std::runtime_error("invalid paid drying deadline");
        }else if(r.dried_expiry)throw std::runtime_error("non-drying dried deadline");
        if(!r.workplace_building||r.workplace_building>r.tick||
           !local(r.source_tile,r.workplace_tile))
            throw std::runtime_error("invalid food workplace identity");
        if(r.task==T::cook){
            const auto expected=cooking::effect(r.before.hunger,r.level,r.cooking_credit_before);
            if(r.cooking_credit_before>=probability::full||
               r.cooking_credit_after!=expected.credit||
               r.before.hunger<r.after.hunger||r.before.hunger-r.after.hunger!=expected.relief)
                throw std::runtime_error("invalid actual cooking fractional benefit");
            if(r.reserve_building||r.reserve_tile)
                throw std::runtime_error("cooking receipt has a reserve destination");
            return;
        }
        if(r.cooking_credit_before||r.cooking_credit_after)
            throw std::runtime_error("non-cooking fractional benefit");
        if(!r.reserve_building||r.reserve_building>r.tick||
           !local(r.source_tile,r.reserve_tile)||
           (r.task==T::deposit&&(r.reserve_building!=r.workplace_building||
                               r.reserve_tile!=r.workplace_tile))||
           (r.task==T::start_drying&&r.reserve_building==r.workplace_building))
            throw std::runtime_error("invalid food reserve destination");
    }
#endif
    void stocks(const food_work::Stocks& s){
        out_<<','<<s.food<<','<<s.balance<<','<<s.pending<<','<<s.fuel<<','<<s.hunger;
    }
public:
    explicit FoodWorkEvidence(const std::string& prefix):out_(prefix+".food-work.csv")
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        ,withdrawals_out_(prefix+".food-withdrawals.csv"),deliveries_out_(prefix+".portable-food-deliveries.csv"),tracks_out_(prefix+".animal-tracking.csv"),hunts_out_(prefix+".cooperative-hunting.csv"),seasons_out_(prefix+".seasonal-observations.csv"),routes_out_(prefix+".migration-routes.csv")
#endif
        {
        if(food_work::sink)throw std::runtime_error("food work observer already installed");
        out_.exceptions(std::ios::badbit|std::ios::failbit);
        out_<<"tick,actor_id,recipient_id,community_id,retained_level,source_tile,workplace_tile,role_id,task";
        for(const char* label:{"before","after"})
            for(const char* field:{"food","balance","pending","fuel","hunger"})out_<<','<<field<<'_'<<label;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        out_<<",workplace_building_id,reserve_building_id,reserve_tile,fresh_expiry,dried_expiry,cooking_credit_before,cooking_credit_after";
#endif
        out_<<'\n';
        food_work::context=this;food_work::sink=collect;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(food_work::withdrawal_sink)throw std::runtime_error("duplicate withdrawal observer");
        withdrawals_out_.exceptions(std::ios::badbit|std::ios::failbit);
        withdrawals_out_<<"tick,store_id,recipient_id,provider_id,withdrawn_total,store_tile,source_tile,recipient_tile,balance_before,balance_after,ration_expiry\n";
        food_work::withdrawal_context=this;food_work::withdrawal_sink=collect_withdrawal;
        if(food_work::delivery_sink)throw std::runtime_error("duplicate delivery observer");
        deliveries_out_.exceptions(std::ios::badbit|std::ios::failbit);
        deliveries_out_<<"tick,actor_id,recipient_id,community_id,expiry,gathered_total,source_tile,recipient_tile,retained_level,food_before,food_after\n";
        food_work::delivery_context=this;food_work::delivery_sink=collect_delivery;
        if(food_work::tracking_sink)throw std::runtime_error("duplicate tracking observer");
        tracks_out_.exceptions(std::ios::badbit|std::ios::failbit);
        tracks_out_<<"tick,actor_id,recipient_id,community_id,before_expiry,expiry,source_tile,recipient_tile,retained_level,species,count,before_tile_plus_one\n";
        food_work::tracking_context=this;food_work::tracking_sink=collect_track;
        if(cooperative_hunting::sink)throw std::runtime_error("duplicate cooperative hunt observer");
        hunts_out_.exceptions(std::ios::badbit|std::ios::failbit);
        hunts_out_<<"tick,actor_id,helper_id,community_id,helper_community_id,tile,retained_level,helper_level,species,animals_before,animals_after,meat_before,meat_after,tool_before,tool_after,stone_before,stone_after,kind\n";
        cooperative_hunting::context=this;cooperative_hunting::sink=collect_hunt;
        if(seasonal_observation::sink)throw std::runtime_error("duplicate seasonal observation writer");
        seasons_out_.exceptions(std::ios::badbit|std::ios::failbit);
        seasons_out_<<"tick,actor_id,community_id,building_local_id,previous_tick,store_index,tile,season,retained_level,food,previous_food\n";
        seasonal_observation::context=this;seasonal_observation::sink=collect_season;
        if(migration_routes::sink)throw std::runtime_error("duplicate route writer");
        routes_out_.exceptions(std::ios::badbit|std::ios::failbit);
        routes_out_<<"tick,actor_id,recipient_id,community_id,guide_tile,recipient_tile,destination_tile,retained_level,water,need\n";
        migration_routes::context=this;migration_routes::sink=collect_route;
#endif
    }
    FoodWorkEvidence(const FoodWorkEvidence&)=delete;
    FoodWorkEvidence& operator=(const FoodWorkEvidence&)=delete;
    ~FoodWorkEvidence(){food_work::context=nullptr;food_work::sink=nullptr;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        food_work::withdrawal_context=nullptr;food_work::withdrawal_sink=nullptr;
        food_work::delivery_context=nullptr;food_work::delivery_sink=nullptr;
        food_work::tracking_context=nullptr;food_work::tracking_sink=nullptr;
        cooperative_hunting::context=nullptr;cooperative_hunting::sink=nullptr;
        seasonal_observation::context=nullptr;seasonal_observation::sink=nullptr;
        migration_routes::context=nullptr;migration_routes::sink=nullptr;
#endif
    }
    void drain(){
        if(overflow_)throw std::runtime_error("food work evidence overflow");
        for(std::size_t i=0;i<size_;++i){
            const auto& r=pending_[i];
            if(!r.actor||r.level>5||(r.level&&!r.community)||
               r.source_tile>=std::size_t(width)*height||r.workplace_tile>=std::size_t(width)*height)
                throw std::runtime_error("invalid food work identity");
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            validate_sites(r);
#endif
            out_<<r.tick<<','<<r.actor<<','<<r.recipient<<','<<r.community<<','<<r.level
                <<','<<r.source_tile<<','<<r.workplace_tile<<','<<r.role<<','<<validate(r);
            stocks(r.before);stocks(r.after);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            out_<<','<<r.workplace_building<<','<<r.reserve_building<<','<<r.reserve_tile<<','<<r.fresh_expiry<<','<<r.dried_expiry<<','<<r.cooking_credit_before<<','<<r.cooking_credit_after;
#endif
            out_<<'\n';
        }
        size_=0;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        for(std::size_t i=0;i<withdrawals_count_;++i){
            const auto& r=withdrawals_[i];
            if(!r.tick||!r.store||r.store>=r.tick||!r.recipient||!r.provider||!r.total||
               r.before>storage::capacity||r.before!=r.after+1||
               !local(r.store_tile,r.source_tile)||!local(r.source_tile,r.recipient_tile)||
               (r.ration_expiry&&(r.recipient<3||r.recipient!=r.provider||
                r.ration_expiry<=r.tick||r.source_tile!=r.recipient_tile)))
                throw std::runtime_error("invalid actual reserve withdrawal");
            withdrawals_out_<<r.tick<<','<<r.store<<','<<r.recipient<<','<<r.provider<<','<<r.total
                <<','<<r.store_tile<<','<<r.source_tile<<','<<r.recipient_tile<<','<<r.before<<','<<r.after<<','<<r.ration_expiry<<'\n';
        }
        withdrawals_count_=0;
        for(std::size_t i=0;i<delivery_count_;++i){
            const auto& r=deliveries_[i];
            if(!r.tick||r.actor<3||r.recipient<3||r.actor==r.recipient||!r.community||r.level<1||r.level>5||
               !r.gathered_total||r.food_before<=portable::local_surplus||r.food_after!=r.food_before-1||
               r.tick>UINT64_MAX-(portable::perish_ticks-1)||r.expiry!=r.tick+portable::perish_ticks-1||
               r.source_tile==r.recipient_tile||!local(r.source_tile,r.recipient_tile))
                throw std::runtime_error("invalid paid portable food delivery");
            deliveries_out_<<r.tick<<','<<r.actor<<','<<r.recipient<<','<<r.community<<','<<r.expiry<<','<<r.gathered_total
                <<','<<r.source_tile<<','<<r.recipient_tile<<','<<r.level<<','<<r.food_before<<','<<r.food_after<<'\n';
        }
        delivery_count_=0;
        for(std::size_t i=0;i<track_count_;++i){
            const auto& r=tracks_[i];
            if(!r.tick||r.actor<3||r.recipient<3||r.actor==r.recipient||!r.community||
               r.level<1||r.level>5||r.species>=unsigned(wildlife::wolf)||!r.count||r.count>wildlife::group_limit||
               r.tick>UINT64_MAX-tracking_max_ticks||r.expiry!=r.tick+tracking_base_ticks+r.level||
               bool(r.before_expiry)!=bool(r.before_tile_plus_one)||r.before_expiry>=r.tick||
               r.before_tile_plus_one>std::size_t(width)*height||
               r.source_tile==r.recipient_tile||!local(r.source_tile,r.recipient_tile))
                throw std::runtime_error("invalid actual paid animal tracking receipt");
            tracks_out_<<r.tick<<','<<r.actor<<','<<r.recipient<<','<<r.community<<','<<r.before_expiry<<','<<r.expiry
                <<','<<r.source_tile<<','<<r.recipient_tile<<','<<r.level<<','<<r.species<<','<<r.count<<','<<r.before_tile_plus_one<<'\n';
        }
        track_count_=0;
        for(std::size_t i=0;i<hunt_count_;++i){
            const auto& r=hunts_[i];using K=cooperative_hunting::Kind;
            if(!r.tick||r.actor<3||!r.community||r.tile>=std::size_t(width)*height||!r.level||r.level>5||
               (r.kind==K::prepare? (r.helper||r.helper_community||r.helper_level||r.species!=wildlife::species_count||
                   r.animals_before||r.animals_after||r.meat_before||r.meat_after||r.tool_before||
                   r.tool_after!=construction::tools::durability||!r.stone_before||r.stone_after!=r.stone_before-1):
                (r.kind!=K::harvest||r.helper<3||r.actor==r.helper||!r.helper_community||!r.helper_level||r.helper_level>5||
                 r.species>=unsigned(wildlife::wolf)||!r.animals_before||r.animals_after!=r.animals_before-1||r.meat_before||
                 r.meat_after!=wildlife::yield[r.species]||!r.tool_before||r.tool_before>construction::tools::durability||
                 r.tool_after!=r.tool_before-1||r.stone_before!=r.stone_after)))
                throw std::runtime_error("invalid paid cooperative harvest receipt");
            hunts_out_<<r.tick<<','<<r.actor<<','<<r.helper<<','<<r.community<<','<<r.helper_community
                <<','<<r.tile<<','<<r.level<<','<<r.helper_level<<','<<r.species<<','<<r.animals_before<<','<<r.animals_after
                <<','<<r.meat_before<<','<<r.meat_after<<','<<r.tool_before<<','<<r.tool_after<<','<<r.stone_before
                <<','<<r.stone_after<<','<<unsigned(r.kind)<<'\n';
        }
        hunt_count_=0;
        for(unsigned i=0;i<season_count_;++i){
            const auto& r=seasons_[i];
            if(!r.tick||r.actor<3||!r.community||!r.building||r.building>r.tick||
                r.store>=construction::store_count||r.tile>=std::size_t(width)*height||r.season>3||
                r.season!=calendar::simulation_season(r.tick,r.tile/width,height)||!r.level||r.level>5||
                (r.previous?(r.previous>=r.tick||r.previous/calendar::year_ticks>=r.tick/calendar::year_ticks):
                 r.previous_food!=0))
                throw std::runtime_error("invalid paid seasonal observation");
            seasons_out_<<r.tick<<','<<r.actor<<','<<r.community<<','<<r.building<<','<<r.previous
                <<','<<r.store<<','<<r.tile<<','<<r.season<<','<<r.level<<','<<r.food<<','<<r.previous_food<<'\n';
        }
        season_count_=0;
        for(std::size_t i=0;i<route_count_;++i){
            const auto& r=routes_[i];
            if(!r.tick||r.actor<3||r.recipient<3||r.actor==r.recipient||!r.community||
               !local(r.guide_tile,r.recipient_tile)||r.destination>=std::size_t(width)*height||
               r.destination==r.guide_tile||local(r.recipient_tile,r.destination)||!r.level||r.level>5||
               r.water>1||r.need<12||r.need>100)
                throw std::runtime_error("invalid actual paid route guidance");
            routes_out_<<r.tick<<','<<r.actor<<','<<r.recipient<<','<<r.community<<','<<r.guide_tile
                <<','<<r.recipient_tile<<','<<r.destination<<','<<r.level<<','<<r.water<<','<<r.need<<'\n';
        }
        route_count_=0;
#endif
    }
    void flush(){drain();out_.flush();
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        withdrawals_out_.flush();deliveries_out_.flush();tracks_out_.flush();hunts_out_.flush();seasons_out_.flush();routes_out_.flush();
#endif
    }
};
}
