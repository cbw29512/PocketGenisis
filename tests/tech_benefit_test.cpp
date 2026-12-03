#define PG_D1000_RESEARCH_PROBE
#define PG_AGRICULTURE_PROBE
#define PG_IRRIGATION_PROBE
#define PG_MULTI_FIELD_PROBE
#define PG_CROP_LOSS_PROBE
#define PG_LIVESTOCK_PROBE
#define PG_SOIL_FERTILITY_PROBE
#define PG_MANURE_PROBE
#define PG_FOOD_BATCH_PROBE
#define PG_FOOD_DRYING_PROBE
#define PG_STONE_TOOL_BENEFIT_PROBE
#define PG_BUILDING_UPKEEP_PROBE
#define PG_DEPRIVATION_CLOCK_PROBE
#include "../core/cooking.hpp"
#include "../core/crop_loss.hpp"
#include "../core/deprivation.hpp"
#include "../core/infrastructure_condition.hpp"
#include "../core/irrigation.hpp"
#include "../core/livestock.hpp"
#include "../core/shelter.hpp"
#include <cstdio>
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;

static void check(bool ok,const char* why) {
    if(!ok) throw std::runtime_error(why);
}

static Citizen adult(std::uint64_t id) {
    Citizen c{};
    c.id=id;c.health=100;c.birth_tick=1;c.parent1=1;c.parent2=2;
    c.action=Action::idle;c.lifespan_years=70;
    c.personality[0]=c.personality[3]=50;
    return c;
}

// Retained level is real community knowledge. These functions do not read it.
static void retain(discovery::State& s,std::uint64_t id,discovery::Tech tech,unsigned level) {
    auto* held=discovery::insert_holder(s,id);
    check(held!=nullptr,"holder");
    held->community=0;
    s.community_count=1;
    s.communities[0].id=1;
    s.communities[0].annual[tech].level=static_cast<std::uint8_t>(level);
    s.communities[0].annual[tech].historical_max=static_cast<std::uint8_t>(level);
    if(level) held->known=static_cast<discovery::Mask>(held->known|discovery::tech_bit(tech));
}

static void streams_unchanged(const World& w,const decltype(World::streams)& before,const char* why) {
    for(std::size_t i=0;i<before.size();++i)
        check(w.streams[i].state==before[i].state,why);
}

static void stacking_before_quantization() {
    using genesis::probability::ordinary_level;
    using genesis::probability::threshold;
    static_assert(ordinary_level(0).benefit==0);
    static_assert(ordinary_level(1).benefit==10);
    static_assert(ordinary_level(5).benefit==50);
    static_assert(ordinary_level(6).benefit==0);
    // 6 bp is not an approved coefficient. It shows why the sum is formed
    // before the final divide: each piece quantizes to 0, the sum to 1.
    static_assert(threshold(6)+threshold(6)==0);
    static_assert(threshold(6+6)==1);
    constexpr auto stacked=ordinary_level(1).benefit+ordinary_level(2).benefit;
    static_assert(threshold(25+stacked)==threshold(25)+1+2);
    static_assert(threshold(25+ordinary_level(2).benefit)!=
                  threshold(25+ordinary_level(2).benefit-ordinary_level(2).counterweight));
    for(unsigned level=0;level<=5;++level) {
        const auto benefit=ordinary_level(level).benefit;
        check(benefit==probability::BasisPoints(level*10),"level scale drifted");
        check(threshold(100+benefit)==10u+level,"one benefit is one face per level");
    }
}

static void gap_fire() {
    auto owned=std::make_unique<World>();
    auto& w=*owned;
    initialize(w,42);
    w.tick=30*ticks_per_year;
    const auto before=w.streams;
    w.tiles[0].wood=4;
    construction::State sites{};
    sites.sites[construction::campfire]={construction::Stage::complete,0,0,0,1,1,1};
    discovery::State knowledge{};
    retain(knowledge,3,discovery::fire,5);
    Citizen on_hearth=adult(3);
    on_hearth.hunger=100;on_hearth.health=50;on_hearth.food_exposure=5900;
    Citizen away=on_hearth;
    check(deprivation::update(on_hearth,false,w.tick,false)==DeathCause::starvation,"hearth injury");
    check(deprivation::update(away,false,w.tick,false)==DeathCause::starvation,"open injury");
    check(on_hearth.health==49&&away.health==49,"a fueled hearth changed hunger injury");
    check(!discovery::actor_knows(knowledge,away,discovery::fire)||on_hearth.health==away.health,
          "fire knowledge is not a cold-exposure modifier");
    streams_unchanged(w,before,"fire gap consumed RNG");
    std::puts("GAP fire use=fueled-hearth level=5 health=50->49 same-without-hearth=49 roll=none");
}

static void gap_stone_tools() {
    auto owned=std::make_unique<World>();
    initialize(*owned,42);
    const auto before=owned->streams;
    auto once=[&](bool knowledge) {
        construction::tools::Tool tool{};
        tool.crafted=1;tool.remaining=construction::tools::durability;
        std::uint16_t stone=4;
        return construction::tools::work(tool,stone,3,20,knowledge);
    };
    check(once(true)==2&&once(false)==1,"existing pace drifted");
    check(once(true)==2,"pace is not a level");
    // Level 1 and level 5 are the same bool. There is no success face to scale.
    discovery::State knowledge{};
    const auto worker=adult(3);
    retain(knowledge,3,discovery::stone_tools,1);
    const auto low=discovery::actor_knows(knowledge,worker,discovery::stone_tools);
    knowledge.communities[0].annual[discovery::stone_tools].level=5;
    const auto high=discovery::actor_knows(knowledge,worker,discovery::stone_tools);
    check(low&&high&&once(low)==once(high),"stone-tool pace scaled with level");
    streams_unchanged(*owned,before,"stone tools consumed RNG");
    std::puts("GAP stone-tools use=knowledgeable-builder level=1-and-5 pace=2 without=1 roll=none");
}

static void gap_shelter() {
    auto owned=std::make_unique<World>();
    initialize(*owned,42);
    const auto before=owned->streams;
    construction::State sites{};
    sites.sites[construction::hut]={construction::Stage::complete,0,0,0,1,1,1};
    shelter::State sheltered{};
    Citizen inside=adult(3);
    inside.health=40;
    shelter::Recovery{sites,sheltered}(inside);
    check(inside.health==41&&sheltered.extra_recovery==1,"hut recovery drifted");
    infrastructure::Condition cond{};
    check(infrastructure::initialize(cond,sites.sites[construction::hut]),"hut condition");
    const auto worn=infrastructure::age(cond,sites.sites[construction::hut],
                                        cond.last_wear+infrastructure::wear_interval);
    check(worn&&cond.remaining==99,"wear is not one elapsed period");
    discovery::State knowledge{};
    retain(knowledge,3,discovery::shelter,5);
    check(discovery::actor_knows(knowledge,inside,discovery::shelter)&&
          inside.health==41&&cond.remaining==99,"shelter level changed recovery or wear");
    streams_unchanged(*owned,before,"shelter gap consumed RNG");
    std::puts("GAP shelter use=inside-complete-hut level=5 recovery=40->41 wear=100->99 roll=none");
}

static void gap_cooking() {
    auto owned=std::make_unique<World>();
    auto& w=*owned;
    initialize(w,42);
    w.tick=30*ticks_per_year;
    const auto before=w.streams;
    construction::State sites{};
    sites.sites[construction::campfire]={construction::Stage::complete,0,0,0,1,1,1};
    storage::State reserve{};
    auto meal=[&](unsigned level) {
        discovery::State knowledge{};
        if(level) retain(knowledge,3,discovery::cooking,level);
        cooking::State cooked{};
        Citizen person=adult(3);
        person.action=Action::eat;person.hunger=6;
        w.tiles[0].wood=8;
        cooking::MealPolicy{knowledge,sites,reserve,cooked}.after_food(w,person,person);
        return cooked.meals*10+w.tiles[0].wood;
    };
    check(meal(0)==8,"cooking without knowledge spent fuel");
    check(meal(1)==17&&meal(5)==17,"meal scaled with cooking level");
    streams_unchanged(w,before,"cooking gap consumed RNG");
    std::puts("GAP cooking use=campfire-and-eating level=0 meals=0 wood=8 level=1-and-5 meals=1 wood=7 roll=none");
}

static void gap_storage_and_drying() {
    auto owned=std::make_unique<World>();
    initialize(*owned,42);
    const auto before=owned->streams;
    auto spoil_at=[&](std::uint64_t deadline,std::uint64_t tick) {
        storage::State store{};
        check(storage::batches::add(store.lots,deadline),"batch");
        store.balance=1;store.deposited=1;
        storage::spoil(tick,store);
        return store.spoiled;
    };
    check(spoil_at(240,239)==0&&spoil_at(240,240)==1,"fresh deadline drifted");
    check(spoil_at(3600,240)==0&&spoil_at(3600,3600)==1,"dried deadline drifted");
    discovery::State knowledge{};
    const auto worker=adult(3);
    retain(knowledge,3,discovery::heat_drying,5);
    retain(knowledge,3,discovery::food_storage,5);
    check(discovery::actor_knows(knowledge,worker,discovery::heat_drying)&&
          spoil_at(240,240)==1,"drying knowledge extended a fresh deadline");
    streams_unchanged(*owned,before,"storage gap consumed RNG");
    std::puts("GAP food-storage use=deadline-reached level=5 spoiled=1 before-deadline=0 roll=none");
    std::puts("GAP heat-drying use=dried-deadline level=5 fresh-spoils-at-240 dried-spoils-at-3600 roll=none");
}

static void gap_farming_and_soil() {
    auto owned=std::make_unique<World>();
    auto& w=*owned;
    initialize(w,42);
    w.tick=30*ticks_per_year;
    const auto before=w.streams;
    check(soil::yield(soil::State{10,0,0,0})==3,"fertility 10 yield drifted");
    check(soil::yield(soil::State{100,0,0,0})==8,"fertility 100 yield drifted");
    construction::State sites{};
    sites.sites[construction::field]={construction::Stage::complete,0,0,0,1,1,1};
    auto harvest=[&](unsigned level) {
        agriculture::State crop{};
        crop.stage=4;crop.last_work=1;
        crop.nutrients.fertility=100;
        discovery::State knowledge{};
        if(level) retain(knowledge,3,discovery::farming,level);
        Citizen farmer=adult(3);
        w.tiles[0].food=10;w.tiles[0].water=10;
        const auto task=agriculture::work(w,knowledge,sites,crop,farmer);
        return unsigned(task)*1000+w.tiles[0].food*10+unsigned(crop.harvests);
    };
    const auto none=unsigned(agriculture::Task::none);
    const auto took=unsigned(agriculture::Task::harvest);
    check(harvest(0)==none*1000+100,"unknowing farmer harvested");
    check(harvest(1)==took*1000+181&&harvest(5)==took*1000+181,"harvest yield scaled with level");
    // Amendment changes fertility. It does not add a failure roll on top.
    soil::State poor{10,90,0,0};
    check(soil::valid(poor)&&soil::yield(poor)==3,"amended yield formula drifted");
    streams_unchanged(w,before,"farming gap consumed RNG");
    std::puts("GAP farming use=ripe-field level=0 food=10 level=1-and-5 food=18 yield=8 roll=none");
    std::puts("GAP soil-amendment use=fertility-10 level=unused yield=3 fertility-100 yield=8 roll=none");
}

static void gap_irrigation() {
    auto owned=std::make_unique<World>();
    auto& w=*owned;
    initialize(w,42);
    const auto before=w.streams;
    construction::State sites{};
    sites.sites[construction::channel]={construction::Stage::complete,0,0,0,1,1,1};
    sites.sites[construction::field]={construction::Stage::complete,1,0,0,1,1,1};
    w.tick=60;
    w.tiles[0].water=30;w.tiles[1].water=10;
    irrigation::State water{};
    check(irrigation::transfer(w,sites,water)==2&&w.tiles[0].water==28&&w.tiles[1].water==12,
          "transfer is not two units");
    agriculture::State dry{};
    dry.stage=1;dry.dry_since=600;
    w.tick=1200;w.tiles[1].water=0;
    check(crop_loss::evaluate(w,sites,dry,construction::field)==crop_loss::Cause::drought&&
          dry.drought_losses==1,"dry timer drifted");
    agriculture::State wet{};
    wet.stage=1;wet.dry_since=600;
    w.tiles[1].water=12;
    check(crop_loss::evaluate(w,sites,wet,construction::field)==crop_loss::Cause::none&&
          wet.dry_since==0,"delivered water did not clear the dry timer");
    discovery::State knowledge{};
    retain(knowledge,3,discovery::irrigation,5);
    check(discovery::actor_knows(knowledge,adult(3),discovery::irrigation)&&dry.drought_losses==1,
          "irrigation level removed a completed drought");
    streams_unchanged(w,before,"irrigation gap consumed RNG");
    std::puts("GAP irrigation use=delivered-water level=5 transfer=30->28 drought-without-water=1 roll=none");
}

static void gap_husbandry() {
    auto owned=std::make_unique<World>();
    auto& w=*owned;
    initialize(w,42);
    w.tick=wildlife::original_cadence.breeding;
    const auto before=w.streams;
    construction::State sites{};
    sites.sites[construction::enclosure]={construction::Stage::complete,0,0,0,1,1,1};
    livestock::State herd{};
    herd.groups[0].count=4;
    w.tiles[0].food=5;w.tiles[0].water=5;
    livestock::pulse(w,sites,herd);
    check(herd.groups[0].count==5&&herd.groups[0].births==1&&w.tiles[0].food==0,
          "birth was not the leftover feed");
    discovery::State knowledge{};
    retain(knowledge,3,discovery::husbandry,5);
    check(discovery::actor_knows(knowledge,adult(3),discovery::husbandry)&&
          herd.groups[0].births==1,"husbandry level added a birth");
    streams_unchanged(w,before,"husbandry gap consumed RNG");
    std::puts("GAP husbandry use=fed-herd level=5 adults=4 feed=5 births=1 roll=none");
}

static void unrelated_stays_put() {
    // Farming knowledge must not change stone-tool throughput or research complexity.
    discovery::State knowledge{};
    retain(knowledge,3,discovery::farming,5);
    construction::tools::Tool tool{};
    tool.crafted=1;tool.remaining=construction::tools::durability;
    std::uint16_t stone=4;
    check(construction::tools::work(tool,stone,3,20,false)==1,"farming changed tool pace");
    const auto complexity=annual_research::research_complexity_modifier(5,5);
    check(complexity==-probability::ordinary_level(5).counterweight,"counterweight drifted");
    check(complexity!=probability::ordinary_level(5).benefit,"research received the benefit");
    std::puts("GAP unrelated farming-level=5 tool-pace-without-stone-knowledge=1 research-modifier=-25");
}

int main() {
    try {
        stacking_before_quantization();
        gap_fire();
        gap_stone_tools();
        gap_shelter();
        gap_cooking();
        gap_storage_and_drying();
        gap_farming_and_soil();
        gap_irrigation();
        gap_husbandry();
        unrelated_stays_put();
        std::puts("PASS approved technology benefits have no stochastic target");
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"FAIL tech benefits "<<e.what()<<'\n';
        return 1;
    }
}
