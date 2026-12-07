#define PG_D1000_RESEARCH_PROBE
#define PG_GARDEN_SANCTUARY_PROBE
#define PG_LAB_TECHNOLOGY_EVIDENCE
#include "../core/discovery.hpp"
#include <array>
#include <iostream>
#include <stdexcept>
using namespace genesis;
namespace d=genesis::discovery;
struct Receipts {std::array<d::ResearchReceipt,4> rows{};unsigned count{};};
static void collect(void* context,const d::ResearchReceipt& row) noexcept {
    auto& receipts=*static_cast<Receipts*>(context);
    if(receipts.count<receipts.rows.size())receipts.rows[receipts.count++]=row;
}
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        World world{};initialize(world,51);world.tick=20*ticks_per_year;
        world.founders[0].x=0;world.founders[0].y=0;
        world.founders[1].x=0;world.founders[1].y=0;
        founder_policy::Sanctuary sanctuary{0,0,1,1,founder_policy::Phase::founding};
        Citizen learner{};learner.id=3;learner.parent1=1;learner.parent2=2;
        learner.birth_tick=1;learner.x=1;learner.y=0;learner.health=100;
        learner.lifespan_years=70;learner.action=Action::idle;
        world.descendants[0]=learner;world.descendant_count=1;world.next_citizen_id=4;

        d::State state{};
        state.first[d::fire]={1,3};
        state.founder_archive=d::tech_bit(d::fire);
        check(d::founder_archive_valid(state),"fixture Founder archive is inconsistent");
        Receipts receipts{};d::research_context=&receipts;d::research_sink=collect;
        World inside=world;inside.descendants[0].x=0;inside.descendants[0].y=0;
        d::State blocked{};blocked.first[d::fire]={1,3};
        blocked.founder_archive=d::tech_bit(d::fire);
        check(d::teach(inside,blocked,&sanctuary).kind==d::EventKind::none&&
              blocked.holder_count==0,
              "Founder archive taught a learner physically inside Eden");
        const auto event=d::teach(world,state,&sanctuary);
        check(event.kind==d::EventKind::taught&&event.tech==d::fire&&event.founder==3,
              "Founder archive did not teach a nearby mortal");
        check(state.holder_count==1&&state.holders[0].id==3&&
              (state.holders[0].known&d::tech_bit(d::fire)),
              "teaching did not create a mortal knowledge holder");
        const auto community=state.holders[0].community;
        check(community<state.community_count&&
              state.communities[community].annual[d::fire].level==1,
              "archive teaching did not grant only entry-level retained knowledge");
        check(state.teachings==1&&!state.attempts&&!state.successes&&
              state.founder_archive==d::tech_bit(d::fire),
              "teaching was incorrectly counted as invention or research");
        check(receipts.count==1&&receipts.rows[0].actor==3&&
              receipts.rows[0].teacher_id==1&&receipts.rows[0].kind==d::EventKind::taught,
              "research evidence omitted the Founder teaching source");

        World distant=world;distant.descendants[0].x=10;distant.descendants[0].y=10;
        d::State no_visit{};no_visit.first[d::fire]={1,3};
        no_visit.founder_archive=d::tech_bit(d::fire);
        check(d::teach(distant,no_visit,&sanctuary).kind==d::EventKind::none&&
              no_visit.holder_count==0,
              "Founder archive taught a mortal who was not near the Garden");

        // Only the second Founder is within the admitted contact radius.
        // This fixture exercises attribution without changing archive policy.
        World second_only=world;
        second_only.founders[0].x=10;second_only.founders[0].y=10;
        d::State second_state{};
        second_state.first[d::fire]={1,3};
        second_state.founder_archive=d::tech_bit(d::fire);
        const auto second=d::teach(second_only,second_state,&sanctuary);
        check(second.kind==d::EventKind::taught&&second_state.teachings==1&&
              !second_state.attempts&&!second_state.successes,
              "nearby second Founder can relay archive knowledge");
        check(receipts.count==2&&receipts.rows[1].teacher_id==2&&
              receipts.rows[1].actor==3&&receipts.rows[1].community!=0,
              "archive teaching incorrectly attributed to distant Founder");
        check(second_state.founder_archive==state.founder_archive&&
              second_state.communities[second_state.holders[0].community].annual[d::fire].level==1,
              "source attribution must not grant extra knowledge");
        const auto dead=world.descendants[0];
        world.archive[0]={dead,world.tick,DeathCause::disease};
        world.archive_count=1;world.descendant_count=0;
        check(state.seen_archive==0&&world.archive_count==1,
              "death fixture did not advance the archive cursor");
        (void)d::reconcile_holders(world,state); // false is normal when no active experiment was abandoned.
        check(state.holder_count==0,"dead holder remained in the active holder table");
        check(state.losses==1,"dead holder loss was not counted exactly once");
        check(state.founder_archive==d::tech_bit(d::fire),
              "last-holder loss erased the permanent Founder archive");
        check(d::founder_archive_valid(state),
              "last-holder loss corrupted Founder archive consistency");
        check(!d::research_eligible(state,0,d::fire,world.tick),
              "Watcher founder was admitted as a research owner");
        d::research_sink=nullptr;d::research_context=nullptr;
        std::cout<<"PASS Founder archive preservation, local teaching and mortal-only research\n";
        return 0;
    }catch(const std::exception& e){
        d::research_sink=nullptr;d::research_context=nullptr;
        std::cerr<<"FAIL Founder archive: "<<e.what()<<'\n';return 1;
    }
}
