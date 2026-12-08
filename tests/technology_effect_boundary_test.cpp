#define PG_D1000_RESEARCH_PROBE
#define PG_STONE_TOOL_BENEFIT_PROBE
#define PG_LAB_TECHNOLOGY_EVIDENCE
#define PG_FOOD_BATCH_PROBE
#define PG_LAB_STORAGE_PRESERVATION_EXPERIMENT
#include "../core/food_store.hpp"
#include "../tools/lab_full_food_watch.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace te=technology_effects;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
static void collect(void* context,const te::ToolReceipt& value) noexcept {
    *static_cast<te::ToolReceipt*>(context)=value;
}
static void capture_research(void* context,const discovery::ResearchReceipt& value) noexcept {
    if(value.admitted)*static_cast<discovery::ResearchReceipt*>(context)=value;
}
int main(){
    try{
        // d100 keeps sub-percent modifiers in basis points until the boundary.
        const auto one=te::success_exposure(true,te::Die::d100,5000,50);
        check(one.configured_bp==5050&&one.baseline_faces==50&&one.effective_faces==50,
              "single level stack was rounded into a false d100 benefit");
        check(te::success_exposure(true,te::Die::d100,5000,100).effective_faces==51,
              "combined benefits were not applied at the final roll boundary");
        check(te::success_exposure(true,te::Die::d1000,5000,50).effective_faces==505,
              "d1000 resolution lost a valid benefit");
        check(!te::success_exposure(false,te::Die::d100,5000,50).eligible,
              "ineligible action received a roll");
        check(!te::success_exposure(true,static_cast<te::Die>(10),5000,50).eligible,
              "invalid die accepted");
        check(te::success_exposure(true,te::Die::d100,9999,INT64_MAX).effective_faces==99,
              "stacked benefit eliminated the possibility of failure");
        check(te::signed_exposure(true,te::Die::d1000,5000,-5).configured_bp==4995&&
              te::signed_exposure(true,te::Die::d1000,5000,-5).effective_faces==499,
              "signed penalty must quantize only after accumulation");
        check(te::signed_exposure(true,te::Die::d1000,5000,INT64_MIN).effective_faces==1,
              "stacked penalty eliminated the possibility of success");
        check(!te::success_exposure(true,te::Die::d1000,5000,-5).eligible,
              "legacy benefit-only behavior must remain unchanged");
        for(const auto die:{te::Die::d100,te::Die::d1000}){
            const auto faces=static_cast<unsigned>(die);
            for(int bp=0;bp<=probability::full;++bp){
                const auto low=te::signed_exposure(true,die,bp,INT64_MIN);
                const auto high=te::signed_exposure(true,die,bp,INT64_MAX);
                const auto neutral=te::signed_exposure(true,die,bp,0);
                check(neutral.baseline_faces==neutral.effective_faces,"neutral modifier changed odds");
                if(neutral.baseline_faces==0||neutral.baseline_faces==faces){
                    check(low.effective_faces==neutral.baseline_faces&&high.effective_faces==neutral.baseline_faces,
                          "technology changed a deterministic die outcome");
                }else{
                    check(low.effective_faces==1&&high.effective_faces==faces-1,
                          "technology erased a possible outcome");
                }
            }
        }
        auto world=std::make_unique<World>();
        initialize(*world,41);
        auto state=std::make_unique<discovery::State>();
        auto& w=*world;auto& knowledge=*state;
        w.tick=20*ticks_per_year;
        Citizen actor{};actor.id=3;actor.health=100;actor.birth_tick=1;actor.action=Action::idle;
        actor.lifespan_years=70;
        w.descendants[0]=actor;w.descendant_count=1;w.next_citizen_id=4;
        knowledge.community_count=2;knowledge.communities[0].id=1;knowledge.communities[1].id=2;
        knowledge.next_community=3;
        auto* holder=discovery::insert_holder(knowledge,3);
        check(holder!=nullptr,"holder allocation failed");
        holder->community=0;holder->known=discovery::tech_bit(discovery::stone_tools);
        auto& tech=knowledge.communities[0].annual[discovery::stone_tools];
        tech.level=2;tech.historical_max=5;
        knowledge.communities[1].annual[discovery::stone_tools].level=5;
        check(te::retained(knowledge,actor,discovery::stone_tools).level==2,
              "historical or unrelated community level leaked");
        check(te::retained(knowledge,w.founders[0],discovery::stone_tools).level==0,
              "Watcher granted a retained level");
        construction::State sites{};
        auto& site=sites.sites[construction::hut];
        site.stage=construction::Stage::building;site.tile=0;site.builder=3;
        site.work=3;site.started=w.tick-1;site.last_work=w.tick-1;
        w.tiles[0].stone=2;
        te::ToolReceipt observed{};
        te::tool_context=&observed;te::tool_sink=collect;
        const auto rng=w.streams[research].state;
        construction::advance(w,knowledge,sites);
        check(observed.actor==3&&observed.community==1&&observed.level==2&&
              observed.work_before==3&&observed.work_after==3&&observed.stone_before==2&&
              observed.stone_after==1&&observed.durability_before==0&&
              observed.durability_after==construction::tools::durability,
              "crafting evidence did not match actual paid work");
        ++w.tick;
        construction::advance(w,knowledge,sites);
        check(observed.work_before==3&&observed.work_after==5&&observed.stone_after==1&&
              observed.durability_after==construction::tools::durability-1,
              "assisted work receipt did not conserve wear and stock");
        check(w.streams[research].state==rng,"observer changed research RNG");
        holder->known=0;tech.level=0;site.work=8;++w.tick;
        construction::advance(w,knowledge,sites);
        check(observed.level==0&&!observed.knowledge&&observed.work_after==9&&
              observed.durability_before==observed.durability_after,
              "lost knowledge still granted tool-assisted work");
        constexpr std::uint64_t shelf_lives[]{240,242,244,247,249,252};
        for(unsigned level=0;level<=5;++level){
            const auto modifier=probability::ordinary_level_v2(level);
            check(modifier.benefit==int(level*100)&&modifier.counterweight==int(level*50),
                  "ordinary technology level scale mismatch");
            check(storage::batches::improved_fresh_life(level)==shelf_lives[level],
                  "food-storage progression lost a level or rounded incorrectly");
        }
        check(storage::batches::improved_fresh_life(6)==240,
              "invalid retained level granted storage improvement");
        holder->known=discovery::tech_bit(discovery::food_storage);
        auto& local_storage=knowledge.communities[0].annual[discovery::food_storage];
        auto& remote_storage=knowledge.communities[1].annual[discovery::food_storage];
        remote_storage.level=5;
        auto& physical_store=sites.sites[construction::store];
        physical_store.stage=construction::Stage::complete;
        physical_store.tile=0;
        w.tiles[0].food=50;
        storage::State bins{};
        lab::full_engine::FoodWatch watch;
        auto before=bins.lots;
        check(storage::deposit(w,sites,bins,w.descendants[0],&knowledge)&&
              bins.lots.expiry[0]==w.tick+240,"remote knowledge extended fresh stock");
        watch.account(before,bins.lots,w.tick);
        before=bins.lots;
        ++w.tick;local_storage.level=5;
        check(storage::deposit(w,sites,bins,w.descendants[0],&knowledge)&&
              bins.lots.expiry[1]==w.tick+252&&bins.deposited==2&&w.tiles[0].food==48,
              "retained storage failed to extend the actual paid batch");
        watch.account(before,bins.lots,w.tick);
        check(watch.fresh_deposited==2&&watch.dried_completed==0,
              "lab statistics omitted an actual extended fresh deposit");
        before=bins.lots;
        local_storage.level=0;
        storage::spoil(w.tick+240,bins);
        check(bins.balance==1&&bins.spoiled==1&&storage::valid(bins),
              "original batch was refreshed or new food spoiled too early");
        watch.account(before,bins.lots,w.tick+240);
        before=bins.lots;
        storage::spoil(w.tick+252,bins);
        check(!bins.balance&&bins.spoiled==2&&storage::valid(bins),
              "improved batch became permanent or lost stock");
        watch.account(before,bins.lots,w.tick+252);
        check(watch.fresh_spoiled==2&&watch.unknown_spoiled==0,
              "lab statistics lost the attribution of extended fresh spoilage");
        for(const auto duration:shelf_lives)
            check(watch.fresh_duration(duration),"lab statistics omitted a valid fresh lifetime");
        check(!watch.fresh_duration(241)&&!watch.fresh_duration(storage::batches::dried_life),
              "lab statistics classified a non-fresh duration as fresh");
        // Complete a real funded Food Storage upgrade on the existing D1000 path.
        w.tick=22*ticks_per_year;
        w.descendants[0].action=Action::idle;
        w.descendants[0].personality[0]=w.descendants[0].personality[3]=50;
        holder->known=discovery::tech_bit(discovery::food_storage)|discovery::tech_bit(discovery::stone_tools);
        local_storage.level=local_storage.historical_max=4;
        auto& capped=knowledge.communities[0].annual[discovery::fire];
        capped.level=capped.historical_max=5;
        const auto& rule=discovery::rules[discovery::food_storage];
        w.tiles[0].wood=rule.wood;w.tiles[0].stone=rule.stone;w.tiles[0].food=rule.food;
        discovery::ResearchReceipt receipt{};
        discovery::research_sink=capture_research;discovery::research_context=&receipt;
        check(discovery::advance(w,knowledge,discovery::probe_cadence).tech==discovery::food_storage&&
              knowledge.material_wood==rule.wood&&knowledge.material_stone==rule.stone&&
              knowledge.material_food==rule.food,"storage research did not pay existing materials");
        for(unsigned n=0;n<discovery::work_required;++n){
            ++w.tick;discovery::advance(w,knowledge,discovery::probe_cadence);
        }
        discovery::research_sink=nullptr;discovery::research_context=nullptr;
        check(receipt.admitted&&receipt.drawn&&receipt.level_before==4&&receipt.complexity_bp==-200,
              "paid storage upgrade did not use its retained-level penalty");
        const auto expected=probability::annual_research_threshold(
            {receipt.baseline_bp,-200,receipt.contributors,true,true,receipt.eligible_population});
        check(receipt.winning_faces==expected&&expected>0&&expected<1000&&
              discovery::retained_research_complexity(discovery::fire,4)==-20,
              "storage penalty changed other research or erased an outcome");
        te::tool_sink=nullptr;te::tool_context=nullptr;
        std::cout<<"PASS technology level boundary and real stone-tool transaction evidence\n";
        return 0;
    }catch(const std::exception& e){
        te::tool_sink=nullptr;te::tool_context=nullptr;
        std::cerr<<"FAIL technology effect boundary: "<<e.what()<<'\n';
        return 1;
    }
}
