#define PG_D1000_RESEARCH_PROBE
#include "../core/discovery_work.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
using namespace genesis::discovery;
static void check(bool ok,const char* why) {
    if(!ok) throw std::runtime_error(why);
}
static Citizen adult(std::uint64_t id,std::uint16_t x,std::uint16_t y,std::uint64_t birth) {
    Citizen c{};
    c.id=id;c.x=x;c.y=y;c.health=100;c.birth_tick=birth;c.parent1=1;c.parent2=2;
    c.action=Action::idle;c.personality[0]=c.personality[3]=50;c.lifespan_years=70;
    return c;
}
static Event finish(World& w,State& s) {
    bool found=false;
    for(std::uint64_t seed=0;seed<10000&&!found;++seed) {
        Rng rng{seed};std::uint32_t roll{};rng.bounded(probability::faces,roll);
        if(roll==0) {w.streams[research].state=seed;found=true;}
    }
    check(found,"winning roll");
    Event event{};
    for(unsigned i=0;i<work_required;++i) {++w.tick;event=advance(w,s,probe_cadence);}
    return event;
}
int main() {
    try {
        auto w=std::make_unique<World>();
        initialize(*w,42);
        State s{};
        auto& a=w->founders[0];auto& b=w->founders[1];
        a.health=b.health=100;a.hunger=b.hunger=0;a.thirst=b.thirst=0;
        a.action=b.action=Action::idle;
        w->tick=30*ticks_per_year;
        auto& tile=w->tiles[0];
        tile.wood=30;tile.stone=20;tile.food=20;
        w->descendants[0]=adult(3,0,0,1);
        w->descendant_count=1;
        // Adolescent and watcher cannot open an experiment.
        w->descendants[0].birth_tick=w->tick-16*ticks_per_year;
        check(advance(*w,s,probe_cadence).kind==EventKind::none,"adolescent researched");
        check(s.attempts==0&&s.material_wood==0,"adolescent labor");
        w->descendants[0].birth_tick=1;
        w->descendant_count=0;
        check(advance(*w,s,probe_cadence).kind==EventKind::none,"watcher researched");
        w->descendant_count=1;
        // Shelter requires stone tools. Fire is already at its ordinary cap, and
        // the tile cannot pay for stone tools or cooking.
        {
            auto* row=insert_holder(s,3);
            check(row&&ensure_community(*w,s,*row,w->descendants[0]),"holder admission");
            row->known=tech_bit(fire);
            s.communities[0].annual[fire].level=5;
            s.communities[0].annual[fire].historical_max=5;
        }
        tile.wood=rules[shelter].wood;tile.stone=rules[shelter].stone;tile.food=0;
        check(advance(*w,s,probe_cadence).kind==EventKind::none,"prerequisite skipped");
        check(s.attempts==0,"prerequisite consumed labor");
        s.holders[holder_index(s,3)].known=0;
        s.communities[0].annual[fire].level=0;
        s.communities[0].annual[fire].historical_max=0;
        tile.wood=40;tile.stone=20;tile.food=20;
        const auto year=w->tick/ticks_per_year;
        const auto fire_start=advance(*w,s,probe_cadence);
        check(fire_start.kind==EventKind::started&&fire_start.founder==3&&fire_start.tech==fire,
              "adult did not start");
        check(s.material_wood==rules[fire].wood&&s.material_stone==rules[fire].stone,"material ledger");
        const ReserveWork reserve{s,probe_cadence};
        check(reserve(*w,w->descendants[0]),"researcher reserved");
        check(!reserve(*w,a)&&!reserve(*w,b),"watcher reserved");
        w->descendants[0].action=Action::move;
        const auto before=s.job.work;
        check(advance(*w,s,probe_cadence).kind==EventKind::none&&s.job.work==before,
              "other action counted as research");
        w->descendants[0].action=Action::idle;
        const auto discovered_fire=finish(*w,s);
        check(discovered_fire.kind==EventKind::discovered&&discovered(s)==1,"first discovery");
        check(w->tick/ticks_per_year==year,"discovery left the year");
        // A second technology can still be invented in that same year.
        tile.wood=rules[stone_tools].wood+5;tile.stone=rules[stone_tools].stone+5;tile.food=5;
        w->tick+=probe_cadence;
        check(advance(*w,s,probe_cadence).kind==EventKind::started,"same-year second invention");
        check(finish(*w,s).kind==EventKind::discovered&&discovered(s)==2,"same-year second discovery");
        check(w->tick/ticks_per_year==year,"second discovery left the year");
        // Only fire is affordable, so the next year's single draw is its upgrade.
        tile.wood=rules[fire].wood;tile.stone=rules[fire].stone;tile.food=0;
        const auto configured_before=s.communities[0].annual[fire].configured_ppm;
        const auto effective_before=s.communities[0].annual[fire].effective_ppm;
        w->tick=(year+1)*ticks_per_year+probe_cadence;
        check(advance(*w,s,probe_cadence).tech==fire,"upgrade was not offered");
        check(finish(*w,s).kind==EventKind::learned,"upgrade was not learned");
        const auto base=static_cast<probability::BasisPoints>(chance(w->descendants[0],fire,w->tick)*100u);
        const auto once=probability::annual_research_threshold(
            {base,annual_research::research_complexity_modifier(1,5),1,true,true});
        const auto twice=probability::annual_research_threshold(
            {base,static_cast<probability::BasisPoints>(annual_research::research_complexity_modifier(1,5)*2),1,true,true});
        const auto added=s.communities[0].annual[fire].effective_ppm-effective_before;
        check(s.communities[0].annual[fire].configured_ppm-configured_before==
                  annual_research::configured_probability_ppm(base),
              "configured probability changed");
        check(added==std::uint64_t(once)*1000u&&added>std::uint64_t(twice)*1000u,
              "counterweight was not applied once");
        check(s.rediscoveries==0&&retained_upgrades(s)==1,"upgrade accounting");
        // Teaching copies the bit and does not spend a research attempt.
        w->descendants[1]=adult(4,0,0,1);
        w->descendant_count=2;
        const auto attempts=s.attempts;
        // A failed teaching scan in the preceding research ticks starts the
        // shared 60-tick teaching cooldown. Verify that it is respected, then
        // advance one full interval before testing the actual knowledge transfer.
        check(teach(*w,s).kind==EventKind::none&&s.attempts==attempts,
              "teaching ignored the shared cooldown or spent research");
        w->tick+=60;
        const auto taught=teach(*w,s);
        check(taught.kind==EventKind::taught&&taught.founder==4&&s.attempts==attempts,
              "teaching failed after cooldown or spent research");
        check(holder_at(s,4)&&(holder_at(s,4)->known&tech_bit(fire)),"learner did not hold fire");
        // Last holder of stone tools dies; fire remains with the other adult.
        w->descendants[0]=w->descendants[1];
        w->descendant_count=1;
        tile.wood=tile.stone=tile.food=0;
        ++w->archive_count;
        check(advance(*w,s,probe_cadence).kind==EventKind::none,"death invented a technology");
        check(s.losses==1&&!world_holds(s,stone_tools)&&world_holds(s,fire),"loss scope");
        check(s.communities[0].annual[stone_tools].level==0&&
              s.communities[0].annual[stone_tools].historical_max>=1,"lost level");
        // Rediscovery is its own result and does not create a second first.
        tile.wood=0;tile.food=0;tile.stone=rules[stone_tools].stone;
        w->tick+=ticks_per_year;
        check(advance(*w,s,probe_cadence).tech==stone_tools,"rediscovery was not offered");
        const auto again=finish(*w,s);
        check(again.kind==EventKind::rediscovered&&s.rediscoveries==1&&discovered(s)==2,
              "rediscovery accounting");
        check(s.first[stone_tools].founder==3,"rediscovery replaced the first inventor");
        // A separate community is not blocked by the other community's annual check.
        tile.wood=tile.stone=tile.food=0;
        w->descendants[1]=adult(5,2,0,1);
        w->descendant_count=2;
        w->tiles[2].wood=rules[fire].wood;w->tiles[2].stone=rules[fire].stone;w->tiles[2].food=0;
        w->tick+=probe_cadence;
        const auto shared_year=w->tick/ticks_per_year;
        // Id 4 already checked fire this year if the upgrade landed here; move a year
        // only for the occupied community by using a person who has no community.
        check(advance(*w,s,probe_cadence).founder==5,"other community was blocked");
        check(w->tick/ticks_per_year==shared_year,"community check changed the year");
        // Elder still qualifies; a founder cannot be the paid researcher.
        s.job={};s.experiment_count=0;
        w->tick=61*ticks_per_year;
        w->descendants[0].birth_tick=1;
        check(founder_policy::may_work(w->descendants[0],w->tick),"elder excluded");
        s.job.active=true;s.job.researcher=1;s.job.work=3;s.job.tech=fire;s.job.last_work_tick=w->tick-1;
        const auto rejected=advance(*w,s,1);
        check(rejected.kind==EventKind::abandoned&&rejected.founder==1&&s.successes==4,
              "watcher labor was accepted");
        check(s.abandoned_labor>=3,"abandoned partial labor was dropped");
        std::cout<<"PASS mortal research admission, labor, loss, teaching and rediscovery\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"FAIL mortal research: "<<e.what()<<'\n';
        return 1;
    }
}
