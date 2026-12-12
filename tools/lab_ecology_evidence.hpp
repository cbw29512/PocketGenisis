#pragma once
#include "lab_evidence_file.hpp"
#include "../core/integrated_world.hpp"
#include "lab_ecology_baseline.hpp"
#include <array>
#include <fstream>
#include <string>
#include <stdexcept>

namespace genesis::lab {
// Read-only snapshot of real stocks and cumulative transactions.
// The production Citizen and World layouts are not modified.
class EcologyEvidence {
    EvidenceFile out_;
#ifdef PG_ROOTED_FORAGE_PROBE
    EvidenceFile rooted_;
    std::uint64_t initial_forage_{};
    bool initial_forage_set_{};
#endif
#ifdef PG_WILDLIFE_CAUSE_EVIDENCE
    EvidenceFile causes_;
    std::array<std::uint64_t,wildlife::species_count> initial_{};
    bool initial_species_set_{};
#endif
public:
    explicit EcologyEvidence(const std::string& prefix):out_(prefix+".ecology.csv")
#ifdef PG_ROOTED_FORAGE_PROBE
        ,rooted_(prefix+".forage.csv")
#endif
#ifdef PG_WILDLIFE_CAUSE_EVIDENCE
        ,causes_(prefix+".species.csv")
#endif
    {
#ifdef PG_WILDLIFE_CAUSE_EVIDENCE
        causes_.exceptions(std::ios::badbit|std::ios::failbit);
        causes_<<"tick,species,initial,living,births,predation,hunted,displaced,food_only,water_only,both,unclassified,captured"
#ifdef PG_WILDLIFE_AGE_PROBE
                 ",juveniles,adults"
#endif
                 "\n";
#endif
#ifdef PG_ROOTED_FORAGE_PROBE
        rooted_.exceptions(std::ios::badbit|std::ios::failbit);
        rooted_<<"tick,initial,stock,grown,eaten,cleared"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            ",cordage"
#endif
            "\n";
#endif
        out_.exceptions(std::ios::badbit|std::ios::failbit);
        out_<<"tick,deer,rabbit,boar,cattle,chicken,wolf,bear,wild_singleton_groups,"
               "wild_breeding_groups,wild_births,wild_deaths,wild_predation,wild_hunted,"
               "wild_displaced_deaths,wild_other_deaths,wild_migrated,wild_food,wild_water,"
               "wild_captured,fish,fish_occupied_cells,fish_singleton_cells,fish_breeding_cells,"
               "fish_births,fish_deaths,fish_water_deaths,fish_food_deaths,fish_caught,"
               "fish_migrated,fish_forage_grown,fish_forage_eaten,fish_forage,managed_cattle,"
               "managed_chicken,managed_births,managed_deaths,managed_harvested"
#ifdef PG_WILDLIFE_ACCESS_PROBE
               ",wild_water_excursion"
#endif
#ifdef PG_WILDLIFE_ENCOUNTER_PROBE
               ",hunt_attempts,hunt_successes,hunt_energy,hunt_unused"
#endif
               "\n";
    }
    void sample(const integrated::State& s){
        std::array<std::uint64_t,wildlife::species_count> species{};
#ifdef PG_WILDLIFE_AGE_PROBE
        std::array<std::uint64_t,wildlife::species_count> juveniles{};
#endif
        std::uint64_t singles=0,pairs=0,occupied=0,fish_single=0,fish_pairs=0,forage=0;
        for(const auto& t:s.wild.tiles){
            for(std::size_t k=0;k<species.size();++k){
                species[k]+=t.count[k];
#ifdef PG_WILDLIFE_AGE_PROBE
                juveniles[k]+=unsigned(t.young[k])+t.older_young[k];
#endif
                singles+=t.count[k]==1;pairs+=t.count[k]>=2;
            }
        }
        for(const auto& c:s.fish.cells){
            occupied+=c.fish>0;fish_single+=c.fish==1;fish_pairs+=c.fish>=2;
            forage+=c.forage;
        }
        const auto& e=s.ecology;
#ifdef PG_ROOTED_FORAGE_PROBE
        std::uint64_t stock=0;
        for(const auto& t:s.wild.tiles)stock+=t.forage_stock;
        std::uint64_t used=s.wild.forage_cleared;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(!ecology_evidence::add(used,s.wild.raw_hides.bindings.produced,used))
            throw std::runtime_error("Rooted forage output overflow");
#endif
        if(!ecology_evidence::ensure_rooted_baseline(initial_forage_set_,initial_forage_,
                stock,s.wild.forage_grown,e.forage_eaten,used))
            throw std::runtime_error("Rooted forage ledger mismatch");
        rooted_<<s.world.tick<<','<<initial_forage_<<','<<stock<<','<<s.wild.forage_grown
               <<','<<e.forage_eaten<<','<<s.wild.forage_cleared
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
               <<','<<s.wild.raw_hides.bindings.produced
#endif
               <<'\n';
        rooted_.flush();
#endif
#ifdef PG_WILDLIFE_CAUSE_EVIDENCE
        constexpr const char* names[]{"deer","rabbit","boar","cattle","chicken","wolf","bear"};
        std::uint64_t total_births=0,total_deaths=0;
        for(std::size_t k=0;k<species.size();++k){
            const auto& a=e.by_species[k];
            const auto captured=k==wildlife::cattle?s.animals.groups[0].captured:
                                k==wildlife::chicken?s.animals.groups[1].captured:0;
            std::uint64_t deaths{};
            if(!ecology_evidence::wildlife_deaths(a.predation,a.hunted,a.displaced,a.food,
                    a.water,a.both,a.unclassified,deaths)||
               !ecology_evidence::ensure_population_baseline(initial_species_set_,initial_[k],
                    species[k],a.births,deaths,captured))
                throw std::runtime_error("species population ledger mismatch");
            total_births+=a.births;total_deaths+=deaths;
            causes_<<s.world.tick<<','<<names[k]<<','<<initial_[k]<<','<<species[k]<<','<<a.births<<','
                <<a.predation<<','<<a.hunted<<','<<a.displaced<<','<<a.food<<','<<a.water<<','
                <<a.both<<','<<a.unclassified<<','<<captured;
#ifdef PG_WILDLIFE_AGE_PROBE
            if(juveniles[k]>species[k])throw std::runtime_error("juvenile count exceeds population");
            causes_<<','<<juveniles[k]<<','<<species[k]-juveniles[k];
#endif
            causes_<<'\n';
        }
        if(total_births!=e.births||total_deaths!=e.deaths)
            throw std::runtime_error("species aggregate ledger mismatch");
        initial_species_set_=true;
        causes_.flush();
#endif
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
            <<births<<','<<deaths<<','<<harvests;
#ifdef PG_WILDLIFE_ACCESS_PROBE
        out_<<','<<e.water_excursion;
#endif
#ifdef PG_WILDLIFE_ENCOUNTER_PROBE
        if(e.hunt_successes>e.hunt_attempts||e.hunt_successes!=e.predation||
           e.hunt_unused>e.hunt_energy)throw std::runtime_error("hunt accounting mismatch");
        out_<<','<<e.hunt_attempts<<','<<e.hunt_successes<<','<<e.hunt_energy<<','<<e.hunt_unused;
#endif
        out_<<'\n';
        out_.flush();
    }
};
}
