#define PG_DISPOSABLE_SCALE_PROBE
#define PG_DISPOSABLE_4096_PROBE
#define PG_INFANT_CARE_PROBE
#define PG_SHELTER_CONDITION_PROBE
#define PG_BUILDING_UPKEEP_PROBE
#define PG_HOUSING_OCCUPANCY_PROBE
#define PG_STONE_TOOL_BENEFIT_PROBE
#define PG_REALISTIC_GESTATION_PROBE
#define PG_SCARCITY_EXPLORATION_PROBE
#define PG_CARE_TRIAGE_PROBE
#define PG_AGE_NUTRITION_PROBE
#define PG_RESOURCE_MEMORY_PROBE
#define PG_FAMILY_PROVISIONING_PROBE
#define PG_PORTABLE_SUPPLIES_PROBE
#define PG_DEPRIVATION_CLOCK_PROBE
#define PG_INHERITED_ENDURANCE_PROBE
#define PG_INHERITED_PERCEPTION_PROBE
#define PG_INHERITED_CONSTITUTION_PROBE
#define PG_INHERITED_STRENGTH_PROBE
#define PG_INHERITED_INTELLIGENCE_PROBE
#define PG_RPG_BIRTH_ROLL_PROBE
#define PG_RPG_MATURATION_PROBE
#define PG_PARENTAL_DEVELOPMENT_PROBE
#define PG_RPG_AGING_PROBE
#define PG_WILDLIFE_BREEDING_PROBE
#define PG_HABITAT_ECOLOGY_PROBE
#define PG_WILDLIFE_TOLERANCE_PROBE
#define PG_WILDLIFE_BUDGET_PROBE
#define PG_AQUATIC_HABITAT_PROBE
#define PG_WILDLIFE_MOVEMENT_BUDGET_PROBE
#define PG_WILDLIFE_SPECIES_CLOCK_PROBE
#define PG_WINTER_FORAGE_PROBE
#include "integrated_profile.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
int main(){
    try{
        auto terrain=std::make_unique<terrain_probe::State>();
        auto sites=std::make_unique<construction::State>();
        auto wild=std::make_unique<wildlife::Wildlife>();
        const terrain_renewal::Policy policy{*terrain,{*sites},*wild};
        using B=terrain_probe::Biome;
        const auto check=[&](B biome,unsigned expected,bool built){
            terrain->cells[0].biome=biome;wild->developed[0]=built;
            Tile t{};Production p{};
            for(unsigned pulse=1;pulse<=100;++pulse)
                terrain_renewal::renew_tile(t,p,0,32400+pulse*60,0,0,0,policy);
            if(t.food!=expected||p.food!=expected)
                throw std::runtime_error("unexpected winter food renewal");
        };
        check(B::forest,35,false);check(B::lowland,20,false);
        check(B::grassland,10,false);check(B::dryland,0,false);
        check(B::forest,0,true);
        std::cout<<"PASS: seasonal forage, biome variation and developed land restriction\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
