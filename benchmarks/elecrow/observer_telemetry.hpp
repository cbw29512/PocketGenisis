#pragma once
#include "observer_population.hpp"
#include "../../storage/world_identity.hpp"
#include <cstdio>
namespace genesis::observer {
// Output-only snapshot. Caller supplies the last verified checkpoint state.
// Never writes to World, RNG, SD card, or network; no heap allocation.
inline constexpr std::size_t telemetry_capacity=1024;
inline std::size_t telemetry_json(char* out,std::size_t capacity,const World& w,
    const storage::world_identity::Identity& id,std::uint64_t generation,unsigned rules) noexcept {
    if(!out||!capacity)return 0;
    out[0]=0;
    if(!storage::world_identity::valid(id)||!generation||!rules||
       w.descendant_count>w.descendants.size()||w.archive_count>w.archive.size()||
       w.pregnancy_count>w.pregnancies.size())return 0;
    char uuid[33]{};
    constexpr char hex[]="0123456789abcdef";
    for(unsigned i=0;i<16;++i){
        uuid[i*2]=hex[id.uuid[i]>>4];uuid[i*2+1]=hex[id.uuid[i]&15];
    }
    const auto p=population_stats(w);
    std::uint64_t food=0,water=0,wood=0,stone=0;
    for(const auto& t:w.tiles){food+=t.food;water+=t.water;wood+=t.wood;stone+=t.stone;}
    const auto u=[](std::uint64_t n){return static_cast<unsigned long long>(n);};
    const int length=std::snprintf(out,capacity,
      "{\"schema_version\":1,\"rules_version\":%u,\"world_id\":\"%s\",\"official\":%s,"
      "\"tick\":\"%llu\",\"checkpoint_generation\":\"%llu\",\"history_scope\":\"resident\","
      "\"founder_count\":%u,\"living_descendants\":%u,\"recorded_deaths\":%u,"
      "\"recorded_live_births\":%u,\"fatal_births\":%u,\"active_pregnancies\":%u,"
      "\"lost_gestations\":\"%llu\",\"life_stages\":[%u,%u,%u,%u,%u],"
      "\"death_causes\":[%u,%u,%u,%u,%u,%u],\"unknown_deaths\":%u,"
      "\"food\":\"%llu\",\"water\":\"%llu\",\"wood\":\"%llu\",\"stone\":\"%llu\"}",
      rules,uuid,id.official?"true":"false",u(w.tick),u(generation),
      unsigned(p.founders),unsigned(p.descendants),unsigned(p.deaths),
      unsigned(p.live_births),unsigned(p.fatal_births),unsigned(p.pregnancies),u(p.lost_gestations),
      p.stages[0],p.stages[1],p.stages[2],p.stages[3],p.stages[4],
      p.causes[0],p.causes[1],p.causes[2],p.causes[3],p.causes[4],p.causes[5],
      unsigned(p.unknown),u(food),u(water),u(wood),u(stone));
    if(length<=0||static_cast<std::size_t>(length)>=capacity){out[0]=0;return 0;}
    return static_cast<std::size_t>(length);
}
}
