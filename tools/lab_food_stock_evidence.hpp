#pragma once
#include "../core/integrated_world.hpp"
#include <ostream>
#include <stdexcept>

namespace genesis::lab {
inline constexpr unsigned food_stock_evidence_version=2;
inline void food_stock_header(std::ostream& out){
    out<<"tick,store_index,building_local_id,tile,stored_food,food_deposited,"
         "food_withdrawn,food_spoiled,care_withdrawals,reserve_target,"
         "reserve_refilling,drying_pending,dried_food,drying_fuel,drying_failed";
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    for(unsigned i=0;i<4;++i)out<<",season_"<<i<<"_tick,season_"<<i<<"_food";
#endif
    out<<'\n';
}
inline void food_stock_snapshot(std::ostream& out,const integrated::State& s){
    if(!storage::valid_sites(s.reserve,s.sites)
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
       ||!storage::valid_seasonal(s.world,s.reserve,s.sites)
#endif
       )
        throw std::runtime_error("invalid local reserve before snapshot");
    for(unsigned i=0;i<construction::store_count;++i){
        const auto& site=s.sites.sites[construction::store_slot(i)];
        const auto& stock=storage::local_state(s.reserve,i);
        const bool complete=site.stage==construction::Stage::complete;
        if(!complete&&(stock.balance||stock.deposited||stock.target||
            storage::pending(stock)||stock.refilling||stock.drying_fuel))
            throw std::runtime_error("noncompleted food store owns inventory");
        if(complete&&(!site.started||site.tile>=s.world.tiles.size()||!site.finished||
                      site.finished>s.world.tick))
            throw std::runtime_error("invalid completed store identity");
        out<<s.world.tick<<','<<i<<','<<(complete?site.started:0)<<','
            <<(complete?site.tile:0)<<','<<stock.balance<<','<<stock.deposited<<','
            <<stock.withdrawn<<','<<stock.spoiled<<','<<stock.assisted<<','
            <<stock.target<<','<<stock.refilling<<','<<storage::pending(stock)<<','
            <<stock.dried<<','<<stock.drying_fuel<<','<<stock.drying_failed;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        for(unsigned n=0;n<4;++n)out<<','<<stock.seasonal.observed[n]<<','<<stock.seasonal.food[n];
#endif
        out<<'\n';
    }
}
}
