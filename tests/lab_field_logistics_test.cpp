#define PG_LAB_MVP_WIRING_EXPERIMENT
#define PG_CONFLICT_GATE_FACES 500
#define PG_CONFLICT_ESCALATION_FACES 500
#define PG_CONFLICT_MAX_DAMAGE 100
#include "../tools/lab_full_profile.hpp"
#include "../core/integrated_world.hpp"
#include "../storage/lab_full_checkpoint.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace d=discovery;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
static std::unique_ptr<integrated::State> fixture(unsigned seed){
    auto s=std::make_unique<integrated::State>();auto& w=s->world;
    initialize(w,seed);w.tick=20*ticks_per_year;
    w.descendant_count=1;w.next_citizen_id=4;
    auto& c=w.descendants[0];c=Citizen{};c.id=3;c.birth_tick=1;c.x=10;c.y=10;
    c.health=100;c.personality.fill(50);c.birth_personality=c.personality;
    auto* holder=d::insert_holder(s->knowledge,c.id);
    check(holder!=nullptr,"actual holder");holder->community=0;
    s->knowledge.community_count=1;s->knowledge.communities[0].id=1;
    s->knowledge.next_community=2;
    for(auto tech:{d::stone_tools,d::farming}){
        holder->known=holder->known|d::tech_bit(tech);
        auto* annual=d::reserve_annual(s->knowledge,0,tech);
        check(annual!=nullptr,"retained knowledge");annual->level=annual->historical_max=1;
    }
    s->knowledge.last_opportunity=w.tick-d::normal_cadence+1;
    s->knowledge.last_teaching=w.tick;
    for(auto& t:w.tiles){t.wood=0;t.stone=0;t.food=0;t.water=0;}
    const auto tile=construction::location(c);
    auto& plot=s->sites.sites[construction::field];plot.stage=construction::Stage::complete;
    plot.tile=tile;plot.work=construction::blueprints[construction::field].work;
    plot.started=1;plot.finished=plot.last_work=2;
    w.tiles[tile].water=100;w.tiles[tile].wood=2;w.tiles[tile].stone=3;
    return s;
}
static unsigned local_offer(integrated::State& s){
    unsigned pressure=0;
    multi_field::Work policy{s.knowledge,s.sites,s.reserve,s.farms,s.home,d::normal_cadence};
    const auto result=policy.local_farm_offer(s.world,s.world.descendants[0],pressure);
    check((result==0)==bool(pressure),"actual offer matches physical field slot");
    return pressure;
}
static void paid(integrated::State& s,agriculture::Task expected){
    auto& c=s.world.descendants[0];auto& w=s.world;
    c.action=Action::idle;
    work_accident::Capture work;
    const auto action=agriculture::work(w,s.knowledge,s.sites,s.farms.crops[0],c);
    check(action==expected&&work.pending().work.size()==1&&work.pending().work[0].role==5,
          "actual paid field logistics receives only role-five credit");
    check(agriculture::work(w,s.knowledge,s.sites,s.farms.crops[0],c)==agriculture::Task::none,
          "same tick cannot receive duplicate work");
}
int main(){
    try{
        bool chose_research=false,chose_logistics=false;
        for(unsigned seed=1;seed<=40&&!(chose_research&&chose_logistics);++seed){
            auto s=fixture(seed);auto& w=s->world;auto& c=w.descendants[0];
            const unsigned tile=construction::location(c),donor=tile+1;
            w.tiles[tile].food=10;w.tiles[donor].food=28;
            const auto pressure=career::shortage_bps(14,10);
            check(agriculture::task(w,s->sites,s->farms.crops[0],w.tick+1)==agriculture::Task::supply_seed&&
                  local_offer(*s)==pressure,"physical seed deficit is competing demand");
            check(d::new_research_pressure(w,s->knowledge,c,d::normal_cadence,nullptr)==career::scale,
                  "actual affordable research competitor");
            std::array<career::LocalWorkOffer,10> offers{};
            offers[0]={pressure,50,100,true};offers[8]={career::scale,50,100,true};
            const auto which=career::choose_local_work(offers,w.seed,c.id,w.tick+1,UINT64_C(0x464f4f4443415245));
            livestock::Work policy{{s->knowledge,s->sites,s->reserve,s->farms,s->home,d::normal_cadence},s->wild,s->animals};
            check(policy(w,c),"actual shared field logistics selection");
            if(which==8){
                check(!policy.field_workers[0]&&c.action==Action::idle&&w.tiles[tile].food==10,
                      "research wins without phantom field work");
                chose_research=true;continue;
            }
            check(which==0&&policy.field_workers[0]==c.id,"physical seed supply wins shared selector");
            ++w.tick;paid(*s,agriculture::Task::supply_seed);
            check(w.tiles[tile].food==14&&w.tiles[donor].food==24&&s->farms.crops[0].seed_delivered==4&&
                  c.career_time.ticks[career::work_time::index(5)]==1&&
                  !s->farms.crops[0].plants&&!local_offer(*s),"exact conserved seed transfer removes shortfall");
            chose_logistics=true;
        }
        check(chose_research&&chose_logistics,"both genuine offers selectable");
        {
            auto s=fixture(47);auto& w=s->world;auto& c=w.descendants[0];
            const unsigned tile=construction::location(c),neighbor=tile+1;
            w.tiles[tile].food=100;
            for(auto i:{tile-1,tile+1,tile-width,tile+width})w.tiles[i].food=80;
            w.tiles[neighbor].food=76;
            s->knowledge.last_opportunity=w.tick;
            // Physical logistics still useful when the plot has a manager:
            // a supplemental delivery cannot claim his primary farm job.
            s->farms.roles[0].manager=4;
            check(local_offer(*s)==500&&
                  agriculture::task(w,s->sites,s->farms.crops[0],w.tick+1)==agriculture::Task::distribute,
                  "actual local receiving stock generates distribution demand");
            livestock::Work policy{{s->knowledge,s->sites,s->reserve,s->farms,s->home,d::normal_cadence},s->wild,s->animals};
            check(policy(w,c)&&policy.field_workers[0]==c.id,"actual distribution reserved");
            ++w.tick;paid(*s,agriculture::Task::distribute);
            check(w.tiles[tile].food==96&&w.tiles[neighbor].food==80&&
                  s->farms.crops[0].distributed==4&&!local_offer(*s)&&s->farms.roles[0].manager==4&&
                  !farm_responsibility::appoint(w,s->knowledge,s->sites,s->farms.roles,0,c,agriculture::Task::distribute),
                  "exact physical delivery ends demand without displacing farm owner");
        }
        {
            auto s=fixture(47);auto& w=s->world;auto& c=w.descendants[0];
            const unsigned actor=construction::location(c),field=actor+3,pen=actor+5;
            w.surface_rules=physical_surface_rules_id;
            for(auto& t:w.tiles){t.surface=Surface::land;t.water_body_id=0;t.food=0;t.water=0;}
            for(auto i:{actor-1,actor+1,actor-width,actor+width})w.tiles[i].surface=Surface::river;
            s->sites.sites[construction::field].tile=field;
            w.tiles[field].water=100;w.tiles[field+1].food=28;
            multi_field::Work policy{s->knowledge,s->sites,s->reserve,s->farms,s->home,d::normal_cadence};
            check(agriculture::task(w,s->sites,s->farms.crops[0],w.tick+1)==agriculture::Task::supply_seed&&
                  !policy.productive(w,c)&&c.action==Action::idle&&construction::location(c)==actor,
                  "blocked real field demand cannot consume an imaginary move");
            auto* learned=d::reserve_annual(s->knowledge,0,d::husbandry);
            check(learned!=nullptr,"actual husbandry knowledge");learned->level=learned->historical_max=1;
            auto& enclosure=s->sites.sites[construction::enclosure];enclosure.stage=construction::Stage::complete;
            enclosure.tile=pen;
            auto& animals=livestock::local_state(s->animals,0);animals.groups[0].count=1;
            w.tiles[pen+1].food=40;
            Citizen at=c;at.x=(pen+1)%width;at.y=(pen+1)/width;
            check(livestock::choose(w,s->knowledge,s->sites,s->wild,animals,at,true).task!=livestock::Task::none&&
                  !livestock::seek_work(w,s->knowledge,s->sites,s->wild,animals,c,true)&&
                  c.action==Action::idle&&construction::location(c)==actor,
                  "blocked real herd supply cannot reserve a phantom journey");
        }
        std::cout<<"PASS real field seed and food logistics compete and stop at physical surplus\n";
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
