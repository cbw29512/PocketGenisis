#pragma once
#include "lab_evidence_file.hpp"
#include "../core/integrated_world.hpp"
#include <array>
#include <fstream>
#include <string>

namespace genesis::lab {
// Observer-only monthly aggregation, no RNG draws or world writes.
// Counts and sums preserve denominators for later historical comparisons.
class RegionalStatistics {
    struct Region {
        std::uint64_t tiles{},food{},water{},wood{},stone{},ore{};
        std::array<std::uint64_t,unsigned(terrain_resources::Mineral::count)> ore_by_kind{};
        std::uint64_t founders{},mortals{},health{},hunger{},thirst{},fatigue{};
        std::array<std::uint64_t,5> ages{};
        std::uint64_t complete_sites{},crop_fields{},meteor_material{};
    };
    EvidenceFile out_;
public:
    explicit RegionalStatistics(const std::string& prefix):out_(prefix+".regions.csv"){
        out_.exceptions(std::ios::badbit|std::ios::failbit);
        out_<<"tick,biome,tiles,food,water,wood,stone,ore_units,clay,copper,tin,iron,coal,gold,silver,gem,"
#if defined(PG_LAB_PLANET_ENDOWMENT_EXPERIMENT) || defined(PG_ADVANCED_GEOLOGY_LAB_PROBE)
            <<"petroleum,natural_gas,uranium,lithium,rare_earths,"
#endif
            <<"founders,mortals,mortal_health_sum,mortal_hunger_sum,mortal_thirst_sum,mortal_fatigue_sum,"
            <<"infants,children,adolescents,adults,elders,complete_sites,crop_fields,meteor_material\n";
    }
    void sample(const integrated::State& s){
        std::array<Region,5> regions{};
        const auto region=[&](std::size_t tile)->Region& {
            return regions.at(unsigned(s.terrain.cells.at(tile).biome));
        };
        for(std::size_t i=0;i<s.world.tiles.size();++i){
            auto& row=region(i);const auto& t=s.world.tiles[i];const auto& ore=s.minerals.deposits[i];
            ++row.tiles;row.food+=t.food;row.water+=t.water;row.wood+=t.wood;row.stone+=t.stone;
            row.ore+=ore.remaining;row.ore_by_kind.at(unsigned(ore.kind))+=ore.remaining;
#ifdef PG_EXCEPTIONAL_FALL_PROBE
            row.meteor_material+=s.falls.meteoritic_iron[i];
#endif
        }
        for(const auto& c:s.world.founders)++region(std::size_t(c.y)*width+c.x).founders;
        for(std::size_t i=0;i<s.world.descendant_count;++i){
            const auto& c=s.world.descendants[i];auto& row=region(std::size_t(c.y)*width+c.x);
            ++row.mortals;row.health+=c.health;row.hunger+=c.hunger;row.thirst+=c.thirst;
            row.fatigue+=c.fatigue;++row.ages.at(unsigned(life_stage(c,s.world.tick)));
        }
        for(unsigned i=0;i<construction::site_count;++i){
            const auto& site=s.sites.sites[i];
            if(site.stage!=construction::Stage::complete)continue;
            auto& row=region(site.tile);++row.complete_sites;
            if(construction::kind_at(i)==construction::field)++row.crop_fields;
        }
        for(unsigned i=0;i<regions.size();++i){
            const auto& r=regions[i];
            out_<<s.world.tick<<','<<i<<','<<r.tiles<<','<<r.food<<','<<r.water<<','<<r.wood<<','<<r.stone<<','<<r.ore;
            for(unsigned j=1;j<r.ore_by_kind.size();++j)out_<<','<<r.ore_by_kind[j];
            out_<<','<<r.founders<<','<<r.mortals<<','<<r.health<<','<<r.hunger<<','<<r.thirst<<','<<r.fatigue;
            for(auto age:r.ages)out_<<','<<age;
            out_<<','<<r.complete_sites<<','<<r.crop_fields<<',';
#ifdef PG_EXCEPTIONAL_FALL_PROBE
            out_<<r.meteor_material;
#endif
            out_<<'\n';
        }
        out_.flush();
    }
};
}
