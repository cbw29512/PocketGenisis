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
static bool survey(void*,const prospecting::Receipt&) noexcept {return true;}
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
    for(auto tech:{d::stone_tools,d::ore_recognition,d::soil_amendment}){
        holder->known=holder->known|d::tech_bit(tech);
        auto* annual=d::reserve_annual(s->knowledge,0,tech);
        check(annual!=nullptr,"retained knowledge");annual->level=annual->historical_max=1;
    }
    s->knowledge.last_opportunity=w.tick;s->knowledge.last_teaching=w.tick;
    for(auto& t:w.tiles){t.wood=0;t.stone=0;t.food=0;t.water=0;}
    const auto place=construction::location(c);
    const unsigned pen=place+1,field=place+2;
    w.tiles[field].water=100;
    auto& enclosure=s->sites.sites[construction::enclosure];
    enclosure.stage=construction::Stage::complete;enclosure.tile=pen;
    auto& plot=s->sites.sites[construction::field];
    plot.stage=construction::Stage::complete;plot.tile=field;
    auto& n=s->farms.crops[0].nutrients;n.fertility=20;n.spent=80;
    check(manure::record_local_feed(s->animals.organic,8,pen),"real manure from consumed feed");
    s->minerals.deposits[place]={10,terrain_resources::Mineral::clay,0,0};
    return s;
}
static manure::Offer offer(integrated::State& s){
    return manure::offer(s.world,s.knowledge,s.sites,s.farms,s.animals.organic,s.world.descendants[0]);
}
static void selected_work(integrated::State& s,bool expect_claim,manure::Task expect){
    auto& w=s.world;auto& c=w.descendants[0];
    c.action=Action::idle;
    work_accident::Capture hazard;
    prospecting::Scope geology(w.tick+1);
    livestock::Work policy{{s.knowledge,s.sites,s.reserve,s.farms,s.home,d::normal_cadence},s.wild,s.animals};
    policy.geology=&s.minerals;
    check(policy(w,c),"actual selected logistics work");
    check(policy.soil_count==unsigned(expect_claim),"actual soil reservation count");
    ++w.tick;
    if(expect_claim){
        check(policy.soil_workers[0].task==expect,"actual local logistics task");
        check(manure::paid::commit(w,s.knowledge,s.sites,s.farms,s.animals.organic,c,expect),
              "actual paid soil transaction");
        check(hazard.pending().work.size()==1&&hazard.pending().work[0].role==5,
              "only real soil transaction receives paid work credit");
        check(!manure::paid::commit(w,s.knowledge,s.sites,s.farms,s.animals.organic,c,expect),
              "duplicate same-tick logistics rejected");
    }else check(hazard.pending().work.empty()&&c.action==Action::move,"movement alone earns no work credit");
}
int main(){
    try{
        prospecting::sink=survey;
        bool chose_survey=false,chose_soil=false;
        for(unsigned seed=1;seed<=40&&!(chose_survey&&chose_soil);++seed){
            auto s=fixture(seed);auto& w=s->world;auto& c=w.descendants[0];
            const auto start=construction::location(c);
            check(offer(*s).pressure==5000&&c.x==10&&c.y==10,"read-only depleted soil offer");
            std::array<career::LocalWorkOffer,10> offers{};
            offers[4]={career::scale,50,100,true};offers[9]={5000,50,100,true};
            const auto choice=career::choose_local_work(offers,w.seed,c.id,w.tick+1,UINT64_C(0x464f4f4443415245));
            {
                work_accident::Capture hazard;prospecting::Scope geology(w.tick+1);
                livestock::Work policy{{s->knowledge,s->sites,s->reserve,s->farms,s->home,d::normal_cadence},s->wild,s->animals};
                policy.geology=&s->minerals;
                check(policy(w,c),"shared live selector");
                if(choice==4){
                    check(c.action==Action::prospect&&hazard.pending().work.size()==1&&!policy.soil_count&&
                          s->minerals.deposits[start].survey_progress==1&&c.x==10,"actual survey wins");
                    chose_survey=true;continue;
                }
                check(choice==9&&c.action==Action::move&&c.x==11&&hazard.pending().work.empty()&&
                      !policy.soil_count,"actual logistics wins without credit for travel");
            }
            ++w.tick;
            selected_work(*s,true,manure::Task::collect);
            auto& stock=s->animals.organic;auto& n=s->farms.crops[0].nutrients;
            check(stock.balance==0&&manure::cargo::held(stock.cargoes,c.id)==4&&n.fertility==20&&
                  manure::valid(stock),"paid collection transfers existing manure");
            selected_work(*s,false,manure::Task::none);
            check(c.x==12&&manure::cargo::held(stock.cargoes,c.id)==4,"carried stock arrives before competing work");
            for(unsigned i=0;i<4;++i)selected_work(*s,true,manure::Task::apply);
            check(n.fertility==36&&n.amended==16&&soil::valid(n)&&stock.applied==4&&
                  manure::valid(stock)&&!manure::cargo::held(stock.cargoes,c.id)&&
                  c.career_time.ticks[career::work_time::index(5)]==5&&!offer(*s).pressure,
                  "each paid unit conserved, no more work without supply");
            check(manure::record_local_feed(stock,8,start+1),"new consumption creates physical supply");
            selected_work(*s,false,manure::Task::none);
            selected_work(*s,true,manure::Task::collect);
            check(stock.balance==3&&manure::cargo::held(stock.cargoes,c.id)==1,
                  "only the remaining deficit is collected");
            selected_work(*s,false,manure::Task::none);
            selected_work(*s,true,manure::Task::apply);
            check(n.fertility==40&&n.amended==20&&soil::valid(n)&&manure::valid(stock)&&
                  stock.balance==3&&!manure::cargo::held(stock.cargoes,c.id)&&!offer(*s).pressure,
                  "actual recovered field releases workforce even with physical surplus");
            chose_soil=true;
        }
        check(chose_survey&&chose_soil,"both genuine roles selectable");
        {
            auto s=fixture(47);auto& w=s->world;auto& c=w.descendants[0];
            ++c.x;const auto pen=construction::location(c);
            auto& stock=s->animals.organic;auto& n=s->farms.crops[0].nutrients;
            n.fertility=36;n.spent=64;
            check(manure::record_local_feed(stock,128,pen)&&stock.pollution.burden[pen]==4,
                  "actual overflow creates local recoverable pollution");
            check(offer(*s).task==manure::Task::recover_pollution,"actual local pollution offer");
            selected_work(*s,true,manure::Task::recover_pollution);
            check(stock.pollution.burden[pen]==3&&stock.pollution.recovered==1&&
                  manure::cargo::held(stock.cargoes,c.id)==1&&manure::valid(stock),
                  "recovery uses only needed pollutant, no invented supply");
            selected_work(*s,false,manure::Task::none);
            selected_work(*s,true,manure::Task::apply);
            check(n.fertility==40&&stock.applied==1&&manure::valid(stock)&&!offer(*s).pressure,
                  "actual pollution-to-field cycle stops at adequate fertility");
        }
        prospecting::sink=nullptr;
        std::cout<<"PASS shared soil work demand, supply custody, actual paid logistics and surplus release\n";
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
