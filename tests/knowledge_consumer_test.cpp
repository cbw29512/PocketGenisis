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
#include "../core/cooking.hpp"
#include "../core/farm_planning.hpp"
#include "../core/livestock_planning.hpp"
#include "../core/manure_work.hpp"
#include "../core/infrastructure_condition.hpp"
#include <cstdio>
#include <memory>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why) {
    if(!ok) throw std::runtime_error(why);
}
static Citizen adult(std::uint64_t id,std::uint16_t x,std::uint16_t y) {
    Citizen c{};
    c.id=id;c.x=x;c.y=y;c.health=100;c.birth_tick=1;c.parent1=1;c.parent2=2;
    c.action=Action::idle;c.lifespan_years=70;c.personality[0]=c.personality[3]=50;
    return c;
}
struct Fix {
    std::unique_ptr<World> owned;
    World& w;
    discovery::State knowledge;
    Citizen& worker;
    Citizen& teacher;
    Citizen& watcher;
    explicit Fix(unsigned seed=42)
        : owned(std::make_unique<World>()),w(*owned),worker(w.descendants[0]),
          teacher(w.descendants[1]),watcher(w.founders[0]) {
        initialize(w,seed);
        w.tick=30*ticks_per_year;
        worker=adult(3,0,0);teacher=adult(4,0,0);
        w.descendant_count=2;
        watcher.health=w.founders[1].health=100;
        watcher.action=w.founders[1].action=Action::idle;
        watcher.x=watcher.y=0;
        const auto all=static_cast<discovery::Mask>((1u<<discovery::tech_count)-1u);
        knowledge.known[0]=knowledge.known[1]=all;
        knowledge.community_count=2;
        knowledge.communities[0].id=1;knowledge.communities[1].id=2;
    }
};
static discovery::Holder& row(discovery::State& s,std::uint64_t id) {
    auto* held=discovery::insert_holder(s,id);
    check(held!=nullptr,"holder");
    return *held;
}
// Own bit, own community level, or a different community. Watcher masks stay full.
static void arm(discovery::State& s,std::uint64_t id,discovery::Tech tech,char mode) {
    auto& h=row(s,id);
    const auto bit=discovery::tech_bit(tech);
    h.community=0;
    h.known=static_cast<discovery::Mask>(discovery::rules[tech].prerequisites&~bit);
    s.communities[0].annual[tech].level=0;
    s.communities[1].annual[tech].level=0;
    if(mode=='p') h.known=static_cast<discovery::Mask>(h.known|bit);
    if(mode=='c') s.communities[0].annual[tech].level=1;
    if(mode=='r') s.communities[1].annual[tech].level=1;
}
static void teach_back(Fix& f,discovery::Tech tech) {
    auto& learner=row(f.knowledge,f.worker.id);
    auto& tutor=row(f.knowledge,f.teacher.id);
    const auto need=discovery::rules[tech].prerequisites;
    const auto bit=discovery::tech_bit(tech);
    learner.known=need;learner.community=0;
    f.knowledge.communities[0].annual[tech].level=0;
    tutor.known=static_cast<discovery::Mask>(need|bit);tutor.community=1;
    f.worker.x=f.teacher.x;f.worker.y=f.teacher.y;
    f.worker.action=f.teacher.action=Action::idle;
    f.worker.health=f.teacher.health=100;
    f.worker.hunger=f.teacher.hunger=f.worker.thirst=f.teacher.thirst=0;
    f.w.tick+=60;
    const auto ev=discovery::teach(f.w,f.knowledge);
    check(ev.kind==discovery::EventKind::taught&&ev.tech==static_cast<std::uint8_t>(tech)&&
          ev.founder==f.worker.id,"teach");
}
static void stock(World& w,std::uint16_t tile,unsigned food,unsigned water,unsigned wood,unsigned stone) {
    w.tiles[tile].food=static_cast<std::uint16_t>(food);
    w.tiles[tile].water=static_cast<std::uint16_t>(water);
    w.tiles[tile].wood=static_cast<std::uint16_t>(wood);
    w.tiles[tile].stone=static_cast<std::uint16_t>(stone);
}
static void qualify_farming(Fix& f) {
    construction::State sites{};
    sites.sites[construction::field]={construction::Stage::complete,0,0,0,1,1,1};
    agriculture::State crop{};crop.stage=4;crop.last_work=1;
    stock(f.w,0,10,20,20,20);
    arm(f.knowledge,3,discovery::farming,'c');
    const auto yield=agriculture::expected_yield(crop);
    const auto before=f.w.tiles[0].food;
    check(agriculture::work(f.w,f.knowledge,sites,crop,f.worker)==agriculture::Task::harvest,"community harvest");
    check(f.w.tiles[0].food==before+yield&&crop.harvests==1,"harvest food");
    arm(f.knowledge,3,discovery::farming,'r');
    check(agriculture::work(f.w,f.knowledge,sites,crop,f.worker)==agriculture::Task::none,"remote farming");
    arm(f.knowledge,3,discovery::farming,'c');
    f.worker.health=0;
    check(agriculture::work(f.w,f.knowledge,sites,crop,f.worker)==agriculture::Task::none,"unfit farmer");
    f.worker.health=100;
    crop.stage=4;crop.last_work=1;
    f.w.tiles[0].food=agriculture::stock_cap;
    f.w.tiles[1].food=f.w.tiles[width].food=80;
    check(agriculture::work(f.w,f.knowledge,sites,crop,f.worker)==agriculture::Task::none,"no harvest room");
    crop.stage=4;crop.last_work=1;f.w.tiles[0].food=10;
    sites.sites[construction::field].stage=construction::Stage::empty;
    check(agriculture::work(f.w,f.knowledge,sites,crop,f.worker)==agriculture::Task::none,"no field");
    sites.sites[construction::field].stage=construction::Stage::complete;
    check(agriculture::work(f.w,f.knowledge,sites,crop,f.watcher)==agriculture::Task::none,"watcher harvest");
    arm(f.knowledge,3,discovery::farming,'n');
    check(agriculture::work(f.w,f.knowledge,sites,crop,f.worker)==agriculture::Task::none,"lost farming");
    f.knowledge.first[discovery::farming]={1,3};
    for(std::uint32_t i=0;i<f.knowledge.holder_count;++i)
        f.knowledge.holders[i].known=static_cast<discovery::Mask>(
            f.knowledge.holders[i].known&~discovery::tech_bit(discovery::farming));
    f.knowledge.communities[0].annual[discovery::farming].level=0;
    f.knowledge.communities[1].annual[discovery::farming].level=0;
    bool found=false;
    for(std::uint64_t seed=0;seed<10000&&!found;++seed) {
        Rng rng{seed};std::uint32_t roll{};rng.bounded(probability::faces,roll);
        if(roll==0) {f.w.streams[research].state=seed;found=true;}
    }
    check(found,"winning roll");
    f.knowledge.job={};f.knowledge.job.tech=static_cast<std::uint8_t>(discovery::farming);
    f.knowledge.job.active=true;f.knowledge.job.work=discovery::work_required-1;
    f.knowledge.job.researcher=f.worker.id;f.knowledge.job.last_work_tick=f.w.tick-1;
    const auto ev=discovery::advance(f.w,f.knowledge,discovery::probe_cadence);
    check(ev.kind==discovery::EventKind::rediscovered&&ev.founder==f.worker.id,"rediscovery");
    crop.stage=4;crop.last_work=1;f.w.tiles[0].food=10;
    check(agriculture::work(f.w,f.knowledge,sites,crop,f.worker)==agriculture::Task::harvest,"recovered harvest");
    std::puts("QUALIFY farming knowledge=community worker=health resource=stock infrastructure=field watcher=blocked loss=blocked recovery=rediscovery");
}
static void qualify_planning(Fix& f) {
    construction::State sites{};
    sites.sites[construction::hut]={construction::Stage::complete,0,0,0,1,1,1};
    for(int y=0;y<=8;++y) for(int x=0;x<=8-y;++x) stock(f.w,static_cast<std::uint16_t>(y*width+x),0,0,0,0);
    f.worker.x=5;f.worker.hunger=0;f.worker.thirst=0;f.worker.health=100;f.worker.action=Action::idle;
    arm(f.knowledge,3,discovery::farming,'p');
    check(!farm_planning::seek(f.w,f.knowledge,sites,f.worker),"no field materials");
    stock(f.w,1,20,20,20,20);
    const auto x=f.worker.x;
    check(farm_planning::seek(f.w,f.knowledge,sites,f.worker)&&f.worker.x!=x,"plans a field");
    f.worker.x=5;f.worker.hunger=9;
    check(!farm_planning::seek(f.w,f.knowledge,sites,f.worker),"hungry planner");
    f.worker.hunger=0;
    f.watcher.x=5;
    check(!farm_planning::seek(f.w,f.knowledge,sites,f.watcher),"watcher planner");
    arm(f.knowledge,3,discovery::farming,'n');
    f.worker.x=5;
    check(!farm_planning::seek(f.w,f.knowledge,sites,f.worker),"lost planning");
    teach_back(f,discovery::farming);
    f.worker.x=5;f.worker.y=0;
    check(farm_planning::seek(f.w,f.knowledge,sites,f.worker),"taught planning");
    std::puts("QUALIFY farm-planning knowledge=personal worker=hunger resource=materials infrastructure=hut watcher=blocked loss=blocked recovery=teach");
}
static void qualify_cooking(Fix& f) {
    construction::State sites{};
    sites.sites[construction::campfire]={construction::Stage::complete,0,0,0,1,1,1};
    stock(f.w,0,10,10,8,4);
    f.worker.x=f.worker.y=0;f.worker.hunger=6;f.worker.action=Action::eat;f.worker.health=100;
    arm(f.knowledge,3,discovery::cooking,'c');
    cooking::State cooked{};storage::State reserve{};
    cooking::MealPolicy policy{f.knowledge,sites,reserve,cooked};
    policy.after_food(f.w,f.worker,f.worker);
    check(cooked.meals==1&&cooked.wood==1&&f.w.tiles[0].wood==7,"community meal");
    arm(f.knowledge,3,discovery::cooking,'r');
    f.worker.hunger=6;f.worker.action=Action::eat;
    policy.after_food(f.w,f.worker,f.worker);
    check(cooked.meals==1,"remote cooking");
    arm(f.knowledge,3,discovery::cooking,'c');
    f.w.tiles[0].wood=0;f.worker.hunger=6;f.worker.action=Action::eat;
    policy.after_food(f.w,f.worker,f.worker);
    check(cooked.meals==1,"no fuel");
    f.w.tiles[0].wood=4;f.worker.health=0;
    policy.after_food(f.w,f.worker,f.worker);
    check(cooked.meals==1,"unfit cook");
    f.worker.health=100;sites.sites[construction::campfire].stage=construction::Stage::empty;
    policy.after_food(f.w,f.worker,f.worker);
    check(cooked.meals==1,"no campfire");
    sites.sites[construction::campfire].stage=construction::Stage::complete;
    f.watcher.hunger=6;f.watcher.action=Action::eat;f.watcher.x=f.watcher.y=0;
    policy.after_food(f.w,f.watcher,f.watcher);
    check(cooked.meals==1,"watcher cooking");
    arm(f.knowledge,3,discovery::cooking,'n');
    f.worker.hunger=6;f.worker.action=Action::eat;
    policy.after_food(f.w,f.worker,f.worker);
    check(cooked.meals==1,"lost cooking");
    teach_back(f,discovery::cooking);
    f.worker.x=f.worker.y=0;f.worker.hunger=6;f.worker.action=Action::eat;
    f.w.tiles[0].wood=4;
    policy.after_food(f.w,f.worker,f.worker);
    check(cooked.meals==2&&f.w.tiles[0].wood==3,"taught cooking");
    std::puts("QUALIFY cooking knowledge=community worker=health resource=wood infrastructure=campfire watcher=blocked loss=blocked recovery=teach");
}
static bool startable(Fix& f,construction::State& sites,unsigned slot) {
    return construction::can_start_at(f.w,f.knowledge,sites,0,slot,f.worker);
}
static void qualify_build(Fix& f,const char* name,discovery::Tech tech,unsigned slot,
                          const construction::State& base) {
    construction::State sites=base;
    f.worker.x=f.worker.y=0;f.worker.health=100;f.worker.hunger=0;f.worker.action=Action::idle;
    const auto tile=construction::location(f.worker);
    const auto& bp=construction::blueprints[construction::kind_at(slot)];
    stock(f.w,tile,30,30,bp.wood,bp.stone);
    arm(f.knowledge,3,tech,'p');
    check(startable(f,sites,slot),name);
    f.w.tiles[tile].stone=0;
    check(!startable(f,sites,slot),"no stone");
    f.w.tiles[tile].stone=static_cast<std::uint16_t>(bp.stone);
    f.worker.health=0;
    check(!startable(f,sites,slot),"unfit builder");
    f.worker.health=100;
    f.watcher.x=f.watcher.y=0;
    check(!construction::can_start_at(f.w,f.knowledge,sites,0,slot,f.watcher),"watcher build");
    arm(f.knowledge,3,tech,'n');
    check(!startable(f,sites,slot),"lost build");
    teach_back(f,tech);
    f.worker.x=f.worker.y=0;f.worker.health=100;f.worker.action=Action::idle;
    stock(f.w,construction::location(f.worker),30,30,bp.wood,bp.stone);
    check(startable(f,sites,slot),"taught build");
    std::printf("QUALIFY %s knowledge=personal worker=health resource=stone infrastructure=site watcher=blocked loss=blocked recovery=teach\n",name);
}
static void qualify_stone(Fix& f) {
    construction::State sites{};
    auto& site=sites.sites[construction::campfire];
    site={construction::Stage::building,0,0,3,1,0,1};
    site.builder=f.worker.id;
    site.implement.crafted=1;site.implement.remaining=construction::tools::durability;
    f.worker.x=f.worker.y=0;f.worker.health=100;f.worker.action=Action::idle;
    stock(f.w,0,10,10,10,4);
    arm(f.knowledge,3,discovery::stone_tools,'p');
    check(construction::advance(f.w,f.knowledge,sites).kind==construction::EventKind::none&&site.work==5,"stone pace");
    site.work=3;site.implement.remaining=0;f.w.tiles[0].stone=0;
    check(construction::advance(f.w,f.knowledge,sites).kind==construction::EventKind::none&&site.work==4,"no stone tool stock");
    site.work=3;f.w.tiles[0].stone=1;site.implement.remaining=0;
    construction::advance(f.w,f.knowledge,sites);
    check(site.work==3&&f.w.tiles[0].stone==0&&site.implement.crafted==2,"crafted a tool");
    f.worker.action=Action::eat;site.work=3;site.implement.remaining=4;
    construction::advance(f.w,f.knowledge,sites);
    check(site.work==3,"busy builder");
    f.worker.action=Action::idle;f.worker.x=1;
    construction::advance(f.w,f.knowledge,sites);
    check(site.work==3,"off the site");
    f.worker.x=0;
    arm(f.knowledge,3,discovery::stone_tools,'n');
    site.implement.remaining=4;
    construction::advance(f.w,f.knowledge,sites);
    check(site.work==4,"mask does not grant stone pace");
    f.watcher.x=f.watcher.y=0;site.builder=f.watcher.id;site.work=3;
    check(construction::advance(f.w,f.knowledge,sites).kind==construction::EventKind::abandoned,"watcher builder");
    site={construction::Stage::building,0,0,3,1,0,1};
    site.builder=f.worker.id;site.implement.crafted=1;site.implement.remaining=4;site.implement.assisted=4;
    teach_back(f,discovery::stone_tools);
    f.worker.x=f.worker.y=0;f.worker.action=Action::idle;
    construction::advance(f.w,f.knowledge,sites);
    check(site.work==5,"taught stone pace");
    std::puts("QUALIFY stone-tools knowledge=personal worker=idle resource=stone infrastructure=site watcher=blocked loss=blocked recovery=teach");
}
static void qualify_husbandry(Fix& f) {
    construction::State sites{};
    sites.sites[construction::enclosure]={construction::Stage::complete,1,0,0,1,1,1};
    livestock::State herd{};herd.groups[0].count=4;
    wildlife::Wildlife wild{};
    f.worker.x=1;f.worker.y=0;f.worker.health=100;f.worker.action=Action::idle;
    stock(f.w,1,10,20,10,10);
    arm(f.knowledge,3,discovery::husbandry,'p');
    const auto before=herd.meat_produced;
    check(livestock::work(f.w,f.knowledge,sites,wild,herd,f.worker)==livestock::Task::harvest,"harvests livestock");
    check(herd.groups[0].count==3&&herd.meat_produced>before,"meat moved");
    herd.groups[0].count=1;f.w.tiles[1].food=90;
    check(livestock::choose(f.w,f.knowledge,sites,wild,herd,f.worker).task==livestock::Task::none,"no stock to take");
    herd.groups[0].count=4;f.w.tiles[1].food=10;
    sites.sites[construction::enclosure].stage=construction::Stage::empty;
    check(livestock::choose(f.w,f.knowledge,sites,wild,herd,f.worker).task==livestock::Task::none,"no pen");
    sites.sites[construction::enclosure].stage=construction::Stage::complete;
    f.worker.health=0;
    check(livestock::choose(f.w,f.knowledge,sites,wild,herd,f.worker).task==livestock::Task::none,"unfit herder");
    f.worker.health=100;
    f.watcher.x=1;f.watcher.y=0;
    check(livestock::choose(f.w,f.knowledge,sites,wild,herd,f.watcher).task==livestock::Task::none,"watcher herder");
    arm(f.knowledge,3,discovery::husbandry,'n');
    check(livestock::choose(f.w,f.knowledge,sites,wild,herd,f.worker).task==livestock::Task::none,"lost husbandry");
    teach_back(f,discovery::husbandry);
    f.worker.x=1;f.worker.y=0;herd.groups[0].count=4;f.w.tiles[1].food=10;
    check(livestock::work(f.w,f.knowledge,sites,wild,herd,f.worker)==livestock::Task::harvest,"taught husbandry");
    std::puts("QUALIFY husbandry knowledge=personal worker=health resource=herd infrastructure=pen watcher=blocked loss=blocked recovery=teach");
}
static void qualify_herd_travel(Fix& f) {
    construction::State sites{};
    sites.sites[construction::enclosure]={construction::Stage::complete,1,0,0,1,1,1};
    livestock::State herd{};herd.groups[0].count=1;
    wildlife::Wildlife wild{};
    stock(f.w,0,40,0,10,10);stock(f.w,1,10,100,10,10);
    stock(f.w,2,0,0,0,0);stock(f.w,width+1,0,0,0,0);
    f.worker.x=3;f.worker.y=0;f.worker.health=100;f.worker.hunger=0;f.worker.action=Action::idle;
    arm(f.knowledge,3,discovery::husbandry,'c');
    const auto x=f.worker.x;
    check(livestock::seek_work(f.w,f.knowledge,sites,wild,herd,f.worker)&&f.worker.x<x,"walks to pen work");
    f.worker.x=3;f.worker.hunger=9;
    check(!livestock::seek_work(f.w,f.knowledge,sites,wild,herd,f.worker),"hungry herder");
    f.worker.hunger=0;f.w.tiles[0].food=0;
    check(!livestock::seek_work(f.w,f.knowledge,sites,wild,herd,f.worker),"no feed to carry");
    f.w.tiles[0].food=40;sites.sites[construction::enclosure].stage=construction::Stage::empty;
    f.worker.x=3;
    check(!livestock::seek_work(f.w,f.knowledge,sites,wild,herd,f.worker),"no pen to walk to");
    sites.sites[construction::enclosure].stage=construction::Stage::complete;
    f.watcher.x=3;f.watcher.hunger=0;
    check(!livestock::seek_work(f.w,f.knowledge,sites,wild,herd,f.watcher),"watcher travel");
    arm(f.knowledge,3,discovery::husbandry,'n');f.worker.x=3;
    check(!livestock::seek_work(f.w,f.knowledge,sites,wild,herd,f.worker),"lost herd travel");
    teach_back(f,discovery::husbandry);
    f.worker.x=3;f.worker.y=0;
    check(livestock::seek_work(f.w,f.knowledge,sites,wild,herd,f.worker),"taught herd travel");
    std::puts("QUALIFY husbandry-travel knowledge=community worker=hunger resource=feed infrastructure=pen watcher=blocked loss=blocked recovery=teach");
}
static void qualify_soil(Fix& f) {
    construction::State sites{};
    sites.sites[construction::field]={construction::Stage::complete,0,0,0,1,1,1};
    multi_field::State farms{};
    farms.crops[0].nutrients.fertility=10;farms.crops[0].stage=0;
    manure::Store store{};
    store.feed=2;store.produced=1;store.mortal_carried=1;store.carrier=3;
    f.worker.x=f.worker.y=0;f.worker.health=100;f.worker.action=Action::idle;
    stock(f.w,0,10,20,10,10);
    arm(f.knowledge,3,discovery::soil_amendment,'p');
    check(manure::work(f.w,f.knowledge,sites,farms,store,f.worker,manure::Task::apply),"applies manure");
    check(store.applied==1&&store.mortal_carried==0&&farms.crops[0].nutrients.fertility==14,"soil moved");
    check(manure::valid(store),"manure conserved");
    store.mortal_carried=1;store.carrier=3;store.produced=2;store.balance=0;
    farms.crops[0].nutrients.fertility=80;
    check(!manure::work(f.w,f.knowledge,sites,farms,store,f.worker,manure::Task::apply),"fertile soil");
    farms.crops[0].nutrients.fertility=10;
    sites.sites[construction::field].stage=construction::Stage::empty;
    check(!manure::work(f.w,f.knowledge,sites,farms,store,f.worker,manure::Task::apply),"no field to amend");
    sites.sites[construction::field].stage=construction::Stage::complete;
    f.worker.health=0;
    check(!manure::qualified(f.w,f.knowledge,f.worker),"unfit amender");
    f.worker.health=100;
    check(!manure::work(f.w,f.knowledge,sites,farms,store,f.watcher,manure::Task::apply),"watcher soil");
    arm(f.knowledge,3,discovery::soil_amendment,'n');
    check(!manure::work(f.w,f.knowledge,sites,farms,store,f.worker,manure::Task::apply),"lost soil");
    teach_back(f,discovery::soil_amendment);
    f.worker.x=f.worker.y=0;store.mortal_carried=1;store.carrier=3;
    check(manure::work(f.w,f.knowledge,sites,farms,store,f.worker,manure::Task::apply),"taught soil");
    std::puts("QUALIFY soil-amendment knowledge=personal worker=health resource=manure infrastructure=field watcher=blocked loss=blocked recovery=teach");
}
static void qualify_storage(Fix& f) {
    construction::State sites{};
    sites.sites[construction::store]={construction::Stage::complete,0,0,0,1,1,1};
    sites.sites[construction::campfire]={construction::Stage::complete,0,0,0,1,1,1};
    f.worker.x=f.worker.y=0;f.worker.health=100;f.worker.action=Action::idle;
    stock(f.w,0,40,10,4,4);
    arm(f.knowledge,3,discovery::food_storage,'p');
    arm(f.knowledge,3,discovery::heat_drying,'p');
    // arm(storage) would wipe drying; re-grant drying on top of storage.
    {
        auto& h=row(f.knowledge,3);
        h.known=static_cast<discovery::Mask>(h.known|discovery::tech_bit(discovery::food_storage)|
                                              discovery::tech_bit(discovery::heat_drying));
        f.knowledge.communities[0].annual[discovery::food_storage].level=1;
        f.knowledge.communities[0].annual[discovery::heat_drying].level=1;
    }
    storage::State store{};
    check(storage::deposit(f.w,sites,store,f.worker,&f.knowledge),"dries food");
    check(store.drying_fuel==1&&store.deposited==1&&f.w.tiles[0].wood==3,"drying transaction");
    f.w.tiles[0].wood=0;f.w.tiles[0].food=40;
    storage::State fresh{};
    check(storage::deposit(f.w,sites,fresh,f.worker,&f.knowledge)&&fresh.drying_fuel==0&&fresh.balance==1,"no drying fuel");
    f.w.tiles[0].wood=4;sites.sites[construction::campfire].stage=construction::Stage::empty;
    storage::State unfired{};
    check(storage::deposit(f.w,sites,unfired,f.worker,&f.knowledge)&&unfired.drying_fuel==0,"no drying fire");
    sites.sites[construction::campfire].stage=construction::Stage::complete;
    sites.sites[construction::store].stage=construction::Stage::empty;
    check(!storage::deposit(f.w,sites,store,f.worker,&f.knowledge),"no store");
    sites.sites[construction::store].stage=construction::Stage::complete;
    f.worker.health=0;
    check(!storage::deposit(f.w,sites,store,f.worker,&f.knowledge),"unfit depositor");
    f.worker.health=100;
    check(!storage::deposit(f.w,sites,store,f.watcher,&f.knowledge),"watcher deposit");
    {
        auto& h=row(f.knowledge,3);
        h.known=static_cast<discovery::Mask>(h.known&~discovery::tech_bit(discovery::heat_drying));
        f.knowledge.communities[0].annual[discovery::heat_drying].level=0;
    }
    f.w.tiles[0].food=40;f.w.tiles[0].wood=4;
    storage::State lost_dry{};
    check(storage::deposit(f.w,sites,lost_dry,f.worker,&f.knowledge)&&lost_dry.drying_fuel==0,"lost drying");
    teach_back(f,discovery::heat_drying);
    f.worker.x=f.worker.y=0;f.w.tiles[0].food=40;f.w.tiles[0].wood=4;
    storage::State taught{};
    check(storage::deposit(f.w,sites,taught,f.worker,&f.knowledge)&&taught.drying_fuel==1,"taught drying");
    {
        auto& h=row(f.knowledge,3);
        h.known=static_cast<discovery::Mask>(h.known&~discovery::tech_bit(discovery::food_storage));
        f.knowledge.communities[0].annual[discovery::food_storage].level=0;
    }
    check(!storage::deposit(f.w,sites,taught,f.worker,&f.knowledge),"lost storage");
    teach_back(f,discovery::food_storage);
    f.worker.x=f.worker.y=0;f.w.tiles[0].food=40;
    check(storage::deposit(f.w,sites,taught,f.worker,&f.knowledge),"taught storage");
    std::puts("QUALIFY food-storage knowledge=personal worker=health resource=surplus infrastructure=store watcher=blocked loss=blocked recovery=teach");
    std::puts("QUALIFY heat-drying knowledge=personal worker=health resource=wood infrastructure=campfire watcher=blocked loss=blocked recovery=teach");
}
static void qualify_irrigation(Fix& f) {
    construction::State sites{};
    sites.sites[construction::field]={construction::Stage::complete,1,0,0,1,1,1};
    f.worker.x=f.worker.y=0;f.worker.health=100;f.worker.action=Action::idle;
    stock(f.w,0,10,40,20,20);stock(f.w,1,10,0,0,0);
    arm(f.knowledge,3,discovery::irrigation,'p');
    check(startable(f,sites,construction::channel),"starts a channel");
    f.w.tiles[0].water=10;
    check(!startable(f,sites,construction::channel),"source not spare");
    f.w.tiles[0].water=40;f.w.tiles[1].water=30;
    check(!startable(f,sites,construction::channel),"field not thirsty");
    f.w.tiles[1].water=0;
    f.worker.health=0;
    check(!startable(f,sites,construction::channel),"unfit irrigator");
    f.worker.health=100;
    f.watcher.x=f.watcher.y=0;
    check(!construction::can_start_at(f.w,f.knowledge,sites,0,construction::channel,f.watcher),"watcher channel");
    arm(f.knowledge,3,discovery::irrigation,'n');
    check(!startable(f,sites,construction::channel),"lost irrigation");
    sites.sites[construction::channel]={construction::Stage::complete,0,0,0,1,1,1};
    irrigation::State water{};
    f.w.tick+=60;
    const auto moved=irrigation::transfer(f.w,sites,water);
    check(moved>0&&f.w.tiles[1].water==moved&&water.transfers==1,"channel moves water without a knowledge mask");
    sites.sites[construction::channel].stage=construction::Stage::empty;
    teach_back(f,discovery::irrigation);
    f.worker.x=f.worker.y=0;stock(f.w,0,10,40,20,20);f.w.tiles[1].water=0;
    check(startable(f,sites,construction::channel),"taught irrigation");
    std::puts("QUALIFY irrigation knowledge=personal worker=health resource=spare-water infrastructure=thirsty-field watcher=blocked loss=blocked recovery=teach");
}
static void qualify_repair(Fix& f) {
    construction::State sites{};
    sites.sites[construction::hut]={construction::Stage::complete,0,0,0,1,1,1};
    infrastructure::Condition cond{};
    check(infrastructure::initialize(cond,sites.sites[construction::hut]),"hut condition");
    cond.remaining=90;cond.wear=10;cond.last_wear=f.w.tick;
    f.worker.x=f.worker.y=0;f.worker.health=100;f.worker.action=Action::idle;
    stock(f.w,0,10,10,4,4);
    arm(f.knowledge,3,discovery::shelter,'p');
    f.w.tiles[0].wood=0;
    check(!infrastructure::repair(f.w,f.knowledge,sites,construction::hut,f.worker,cond),"no repair wood");
    f.w.tiles[0].wood=4;f.worker.x=2;
    check(!infrastructure::repair(f.w,f.knowledge,sites,construction::hut,f.worker,cond),"off the hut");
    f.worker.x=0;f.worker.health=0;
    check(!infrastructure::repair(f.w,f.knowledge,sites,construction::hut,f.worker,cond),"unfit repairer");
    f.worker.health=100;
    f.watcher.x=f.watcher.y=0;
    check(!infrastructure::repair(f.w,f.knowledge,sites,construction::hut,f.watcher,cond),"watcher repair");
    check(infrastructure::repair(f.w,f.knowledge,sites,construction::hut,f.worker,cond)&&cond.remaining==100&&
          f.w.tiles[0].wood==3&&f.w.tiles[0].stone==3,"repairs the hut");
    cond.remaining=80;cond.wear=30;cond.last_wear=f.w.tick;
    arm(f.knowledge,3,discovery::shelter,'n');
    check(!infrastructure::repair(f.w,f.knowledge,sites,construction::hut,f.worker,cond),"lost shelter");
    teach_back(f,discovery::shelter);
    f.worker.x=f.worker.y=0;f.w.tiles[0].wood=4;f.w.tiles[0].stone=4;
    cond.last_wear=f.w.tick;
    check(infrastructure::repair(f.w,f.knowledge,sites,construction::hut,f.worker,cond)&&cond.remaining==90,"taught repair");
    std::puts("QUALIFY shelter-repair knowledge=personal worker=health resource=wood+stone infrastructure=hut watcher=blocked loss=blocked recovery=teach");
}
int main() {
    try {
        Fix farm{};qualify_farming(farm);
        Fix plan{};qualify_planning(plan);
        Fix cook{};qualify_cooking(cook);
        {
            Fix fire{};
            construction::State none{};
            qualify_build(fire,"construction-fire",discovery::fire,construction::campfire,none);
        }
        {
            Fix hut{};
            construction::State none{};
            qualify_build(hut,"construction-shelter",discovery::shelter,construction::hut,none);
        }
        {
            Fix store{};
            construction::State none{};
            qualify_build(store,"construction-storage",discovery::food_storage,construction::store,none);
        }
        {
            Fix field{};
            construction::State base{};
            base.sites[construction::hut]={construction::Stage::complete,1,0,0,1,1,1};
            qualify_build(field,"construction-field",discovery::farming,construction::field,base);
        }
        {
            Fix pen{};
            construction::State base{};
            base.sites[construction::hut]={construction::Stage::complete,2,0,0,1,1,1};
            base.sites[construction::field]={construction::Stage::complete,1,0,0,1,1,1};
            qualify_build(pen,"construction-enclosure",discovery::husbandry,construction::enclosure,base);
        }
        Fix stone{};qualify_stone(stone);
        Fix herd{};qualify_husbandry(herd);
        Fix walk{};qualify_herd_travel(walk);
        Fix soil{};qualify_soil(soil);
        Fix bin{};qualify_storage(bin);
        Fix water{};qualify_irrigation(water);
        Fix roof{};qualify_repair(roof);
    } catch(const std::exception& ex) {
        std::fprintf(stderr,"FAIL knowledge consumers: %s\n",ex.what());
        return 1;
    }
    std::puts("PASS mortal and community knowledge gates consumer actions");
}
