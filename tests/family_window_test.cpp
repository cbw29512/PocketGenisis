#define PG_LAB_FAMILY_WINDOW_EXPERIMENT
#include "../tools/lab_full_statistics.hpp"
#include "../storage/lab_world_component.hpp"
#include "../core/family_partner_seek.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>

using namespace genesis;
namespace a=annual_family;
namespace f=family_rules;
namespace b=storage::lab_biology;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct Counts {unsigned draws{},hunger{},no_partner{};};
static void draw(void* context,const a::RollEvidence& e) noexcept {
    auto& c=*static_cast<Counts*>(context);
    if(e.initiator==3)++c.draws;
}
static void reject(void* context,const a::RejectionEvidence& e) noexcept {
    auto& c=*static_cast<Counts*>(context);
    if(e.initiator!=3)return;
    if(e.reason==f::Rejection::hunger)++c.hunger;
    if(e.reason==f::Rejection::no_partner)++c.no_partner;
}
int main(){
    try{
        auto owner=std::make_unique<World>();auto& w=*owner;
        constexpr std::uint64_t year=31;
        const auto start=(year-1)*ticks_per_year;
        std::uint64_t seed=1;
        // Select a deterministic fixture where neither actual die can
        // succeed, even at maximum drive. Failure must consume the draw.
        while(seed<10000&&(a::roll(seed,3,year)<500||a::roll(seed,4,year)<500||
              a::window_start(seed,3,year)>a::slots-f::opportunity_pulses))++seed;
        check(seed<10000,"failed-draw fixture");
        initialize(w,seed);
        w.descendant_count=2;w.next_citizen_id=5;
        for(unsigned i=0;i<2;++i){
            auto& c=w.descendants[i];c=Citizen{};
            c.id=i+3;c.parent1=1;c.parent2=2;c.birth_tick=start-25*ticks_per_year;
            c.x=10;c.y=10;c.health=100;c.nutrition_condition=100;c.reproductive_drive=100;c.purpose=Purpose::gatherer;
        }
        auto& c=w.descendants[0];auto& other=w.descendants[1];
        w.tick=start+a::window_start(seed,c.id,year)*a::interval;
        check(a::window_open(seed,c,w.tick),"window start");
        const auto full=a::odds(c,other,w.tick);
        check(full.base==500&&full.fertility==10000&&full.health_bps==10000&&
              full.nutrition_odds_bps==10000&&full.motivation_bps==10000&&full.effective==500,
              "equal 50 percent peak baseline");
        auto stressed=c;stressed.health=50;
        check(a::odds(stressed,other,w.tick).effective==250,"health halves conception odds");
        stressed=c;stressed.nutrition_condition=0;
        check(a::odds(stressed,other,w.tick).nutrition_odds_bps==9100&&
              a::odds(stressed,other,w.tick).effective==476,"chronic malnutrition modestly reduces conception odds in odds space");
        stressed=c;stressed.reproductive_drive=0;
        check(a::odds(stressed,other,w.tick).effective==275,"motivation is separate from biology");
        check(nutrition::disease_modifier_percent(100)==100&&
              nutrition::disease_modifier_percent(0)==200&&
              nutrition::disease_damage(8,0)==16,"malnutrition increases infection severity");
        auto well_fed=c,malnourished=c;
        well_fed.hunger=malnourished.hunger=100;
        well_fed.food_exposure=malnourished.food_exposure=5850;
        malnourished.nutrition_condition=0;
        // Use the actual adult fixture tick, not tick 1 before either birth.
        // Infant exposure is 400 rather than the adult reference of 100.
        check(life_stage(well_fed,w.tick)==LifeStage::adult&&
              deprivation::exposure_rate(well_fed,w.tick)==100,"adult starvation reference rate");
        deprivation::update(well_fed,false,w.tick,false);
        deprivation::update(malnourished,false,w.tick,false);
        check(well_fed.health==100&&malnourished.health==99,
              "chronic malnutrition increases acute starvation damage");
        auto birth_world=std::make_unique<World>();initialize(*birth_world,93);
        auto birth_parent_a=c,birth_parent_b=other;
        birth_parent_a.nutrition_condition=20;birth_parent_b.nutrition_condition=60;
        Citizen newborn{};
        apply_birth_health(*birth_world,newborn,birth_parent_a,birth_parent_b);
        check(newborn.nutrition_condition==40,"newborn starts from parental nutritional condition");
        const auto healthy_birth_risk=birth_risk(c,other);
        stressed=c;stressed.nutrition_condition=0;
        check(birth_risk(stressed,other)>healthy_birth_risk,"parental nutrition affects birth risk");
        auto nutrition_fixture=c;nutrition_fixture.hunger=72;
        nutrition::update_condition(nutrition_fixture,117);
        check(nutrition_fixture.nutrition_condition==98,"sustained hunger reduces nutrition condition");
        nutrition_fixture.hunger=0;
        nutrition::update_condition(nutrition_fixture,237);
        check(nutrition_fixture.nutrition_condition==99,"adequate food gradually restores nutrition");
        c.nutrition_condition=37;
        const auto nutrition_saved=b::encode(w);
        auto nutrition_loaded=b::decode(nutrition_saved,w.seed,w.tick);
        check(nutrition_loaded->descendants[0].nutrition_condition==37&&
              b::encode(*nutrition_loaded)==nutrition_saved,"nutrition state checkpoint roundtrip");
        c.nutrition_condition=100;
        unsigned opportunities=0;
        for(auto tick=start+a::interval;tick<=start+ticks_per_year;tick+=a::interval)
            opportunities+=a::window_open(seed,c,tick);
        check(opportunities==f::opportunity_pulses,"exact integer window length");
        // One resource on a reachable neighboring tile, not under the Pixel.
        w.tiles[10*width+10].food=0;w.tiles[10*width+10].water=0;
        check(f::eligibility(w,c)==f::Rejection::none,"reachable stock allowed");
        Counts counts{};
        a::roll_context=&counts;a::roll_sink=draw;
        a::rejection_context=&counts;a::rejection_sink=reject;
        c.hunger=25;
        attempt_conception(w,founder_policy::MortalParentAdmission{});
        check(counts.hunger==1&&!counts.draws&&!c.last_reproductive_draw_tick,
              "rejected hunger must not spend the annual die");
        c.hunger=0;w.tick+=a::interval;
        other.x=40;
        attempt_conception(w,founder_policy::MortalParentAdmission{});
        check(counts.no_partner==1&&!counts.draws&&!c.last_reproductive_draw_tick,
              "missing partner must not spend the annual die");
        other.x=10;w.tick+=a::interval;
        const auto rng=w.streams[reproduction].state;
        attempt_conception(w,founder_policy::MortalParentAdmission{});
        check(counts.draws==1&&c.last_reproductive_draw_tick==w.tick&&
              other.last_reproductive_draw_tick==w.tick&&!w.pregnancy_count,
              "failed actual die must consume annual initiation");
        check(w.streams[reproduction].state==rng,"shared RNG not changed");
        const auto saved=b::encode(w);auto loaded=b::decode(saved,w.seed,w.tick);
        check(b::encode(*loaded)==saved,"persistent draw stamp roundtrip");
        w.tick+=a::interval;loaded->tick=w.tick;
        attempt_conception(w,founder_policy::MortalParentAdmission{});
        attempt_conception(*loaded,founder_policy::MortalParentAdmission{});
        check(counts.draws==1&&b::encode(w)==b::encode(*loaded),
              "no extra die after failure or checkpoint reload");
        // Earlier than adulthood or a future stamp must fail validation.
        loaded->descendants[0].last_reproductive_draw_tick=loaded->tick+a::interval;
        check(!b::valid(*loaded),"future stamp admitted");
        // Verify both real movement and physical reachability.
        c.last_reproductive_draw_tick=0;other.last_reproductive_draw_tick=0;
        w.tick=start+a::window_start(seed,c.id,year)*a::interval-1;
        other.x=13;c.x=10;c.perception=100;c.action=Action::idle;
        check(a::seek_partner(w,c)&&c.x==11&&c.action==Action::move,
              "normal one-tile partner seeking failed");
        w.surface_rules=physical_surface_rules_id;
        c.x=10;other.x=12;
        for(unsigned y=0;y<height;++y){
            auto& tile=w.tiles[y*width+11];tile.surface=Surface::ocean;tile.water_body_id=1;
        }
        check(!f::reachable(w,c,other,f::meeting_radius),"partner across water accepted");
        check(!a::seek_partner(w,c),"partner search crossed impassable ocean");
        a::roll_sink=nullptr;a::roll_context=nullptr;
        a::rejection_sink=nullptr;a::rejection_context=nullptr;
        std::cout<<"PASS family opportunity window, rejection evidence, one annual die, restart and land travel\n";
        return 0;
    }catch(const std::exception& error){
        a::roll_sink=nullptr;a::roll_context=nullptr;
        a::rejection_sink=nullptr;a::rejection_context=nullptr;
        std::cerr<<"FAIL family window: "<<error.what()<<'\n';return 1;
    }
}
