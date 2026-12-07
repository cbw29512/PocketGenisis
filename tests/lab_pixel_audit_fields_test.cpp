#define PG_FATIGUE_PROBE
#define PG_RESOURCE_MEMORY_PROBE
#define PG_BUILDING_UPKEEP_PROBE
#define PG_SKILLS_PROBE
#define PG_LAB_FAMILY_WINDOW_EXPERIMENT
#include "../tools/lab_pixel_audit_fields.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        Citizen c{};c.id=3;c.guardian_since_tick=41;c.birth_outcome=BirthOutcome::complicated;
        c.rest_intent=2;c.remembered={7,8};c.maintenance_learned=1;c.last_conception_tick=19;
        c.skills[0]={skills::Id::gathering,2000,3};
        c.diseases[0]={2,0,65};c.diseases[1]={0,42,70};
        std::ostringstream header,values;
        lab::pixel_audit::header(header);lab::pixel_audit::values(values,c);
        check(header.str()==",guardian_since_tick,birth_outcome,rest_intent,remembered_food_tile_plus_one,remembered_water_tile_plus_one,maintenance_learned,last_conception_tick,gathering_yield_remainder,disease_0_illness_pulses,disease_0_immunity_pulses,disease_0_resistance,disease_1_illness_pulses,disease_1_immunity_pulses,disease_1_resistance","stable field order");
        check(values.str()==",41,1,2,7,8,1,19,3,2,0,65,0,42,70","exact raw state and zero values");
        std::cout<<"PASS Pixel audit field alignment and values\n";return 0;
    }catch(const std::exception& e){
        std::cerr<<"FAIL Pixel audit fields: "<<e.what()<<'\n';return 1;
    }
}
