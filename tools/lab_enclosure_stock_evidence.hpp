#pragma once
#include "../core/integrated_world.hpp"
#include <ostream>
#include <stdexcept>
namespace genesis::lab {
inline void enclosure_stock_header(std::ostream& out){
    out<<"tick,pen_index,building_id,tile,cattle,chickens,captured,births,deaths,harvested,"
         "meat,fodder,deposited,released,feed,manure,produced\n";
}
inline void enclosure_stock_snapshot(std::ostream& out,const integrated::State& s){
    if(!livestock::valid(s.animals)||!livestock::valid_sites(s.world,s.sites,s.animals))
        throw std::runtime_error("invalid enclosure stock");
    for(unsigned i=0;i<construction::enclosure_count;++i){
        const auto& site=s.sites.sites[construction::enclosure_slot(i)];
        const auto& local=livestock::local_state(s.animals,i);
        const bool completed=site.stage==construction::Stage::complete;
        const auto& a=local.groups[0];const auto& b=local.groups[1];
        const auto feed=manure::local_feed(s.animals.organic,i);
        out<<s.world.tick<<','<<i<<','<<(completed?site.started:0)<<','
           <<(completed?site.tile:0)<<','<<a.count<<','<<b.count<<','
           <<a.captured+b.captured<<','<<a.births+b.births<<','<<a.deaths+b.deaths<<','
           <<a.harvested+b.harvested<<','<<local.meat_produced<<','<<local.fodder.balance<<','
           <<local.fodder.deposited<<','<<local.fodder.released<<','<<feed<<','
           <<manure::local_balance(s.animals.organic,i)<<','<<feed/2<<'\n';
    }
}
}
