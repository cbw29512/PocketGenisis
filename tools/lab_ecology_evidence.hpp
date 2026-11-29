#pragma once
#include "../core/integrated_world.hpp"
#include <array>
#include <fstream>
#include <string>
#include <stdexcept>

namespace genesis::lab {
// Read-only snapshot of real stocks and cumulative transactions.
// The production Citizen and World layouts are not modified.
class EcologyEvidence {
    std::ofstream out_;
public:
    explicit EcologyEvidence(const std::string& prefix):out_(prefix+".ecology.csv"){
        out_.exceptions(std::ios::badbit|std::ios::failbit);
        out_<<"tick,deer,rabbit,boar,cattle,chicken,wolf,bear,wild_singleton_groups,"
               "wild_breeding_groups,wild_births,wild_deaths,wild_predation,wild_hunted,"
               "wild_displaced_deaths,wild_other_deaths,wild_migrated,wild_food,wild_water,"
               "wild_captured,fish,fish_occupied_cells,fish_singleton_cells,fish_breeding_cells,"
               "fish_births,fish_deaths,fish_water_deaths,fish_food_deaths,fish_caught,"
               "fish_migrated,fish_forage_grown,fish_forage_eaten,fish_forage,managed_cattle,"
               "managed_chicken,managed_births,managed_deaths,managed_harvested\n";
    }
    void sample(const integrated::State& s){
        std::array<std::uint64_t,wildlife::species_count> species{};
        std::uint64_t singles=0,pairs=0,occupied=0,fish_single=0,fish_pairs=0,forage=0;
        for(const auto& t:s.wild.tiles){
            for(std::size_t k=0;k<species.size();++k){
                species[k]+=t.count[k];
                singles+=t.count[k]==1;pairs+=t.count[k]>=2;
            }
        }
        for(const auto& c:s.fish.cells){
            occupied+=c.fish>0;fish_single+=c.fish==1;fish_pairs+=c.fish>=2;
            forage+=c.forage;
        }
        const auto& e=s.ecology;
        if(e.predation+e.hunted+e.displaced_deaths>e.deaths)
            throw std::runtime_error("wild mortality evidence inconsistent");
        out_<<s.world.tick;
        for(auto n:species)out_<<','<<n;
        out_<<','<<singles<<','<<pairs<<','<<e.births<<','<<e.deaths<<','
            <<e.predation<<','<<e.hunted<<','<<e.displaced_deaths<<','
            <<e.deaths-e.predation-e.hunted-e.displaced_deaths<<','<<e.migrated<<','
            <<e.food<<','<<e.water<<','<<livestock::captures(s.animals)<<','
            <<freshwater::population(s.fish)<<','<<occupied<<','<<fish_single<<','<<fish_pairs
            <<','<<s.fish.births<<','<<s.fish.deaths<<','<<s.fish.water_deaths<<','
            <<s.fish.food_deaths<<','<<s.fish.caught<<','<<s.fish.migrated<<','
            <<s.fish.forage_grown<<','<<s.fish.forage_eaten<<','<<forage;
        std::uint64_t births=0,deaths=0,harvests=0;
        for(const auto& g:s.animals.groups){
            births+=g.births;deaths+=g.deaths;harvests+=g.harvested;
        }
        out_<<','<<s.animals.groups[0].count<<','<<s.animals.groups[1].count<<','
            <<births<<','<<deaths<<','<<harvests<<'\n';
        out_.flush();
    }
};
}
