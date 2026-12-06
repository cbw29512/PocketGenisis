#define PG_LAB_CAREER_EVIDENCE
#define PG_SHELTER_CONDITION_PROBE
#define PG_BUILDING_UPKEEP_PROBE
#include "../storage/integrated_checkpoint.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct Capture {
    career::position::Receipt last{};
    unsigned count{};
    static void collect(void* context,const career::position::Receipt& r) noexcept {
        auto& self=*static_cast<Capture*>(context);self.last=r;++self.count;
    }
};
int main(){
    try{
        Capture observed{};
        career::position::context=&observed;career::position::sink=Capture::collect;
        auto sim=std::make_unique<integrated::Simulation>();
        check(sim->create(42),"create");
        auto s=std::make_unique<integrated::State>(sim->state());
        auto& w=s->world;auto& p=w.founders[0];
        const auto tile=construction::location(p);
        auto& hut=s->sites.sites[construction::hut];
        hut={construction::Stage::complete,tile,0,40,1,41,41};
        w.tick=41+25*infrastructure::wear_interval;s->cadence=60;s->laws=world_step::persistable_laws(s->cadence);
        check(infrastructure::sync_shelters(s->shelter_conditions,s->sites,w.tick),"age");
        auto& c=s->shelter_conditions[construction::hut];
        auto& stock=w.tiles[tile];stock.wood=5;stock.stone=5;
        check(!infrastructure::maintain(w,s->knowledge,s->sites,s->shelter_conditions,s->upkeep,p),"untrained worker");
        s->knowledge.known[0]=discovery::tech_bit(discovery::shelter);
        p.thirst=12;
        check(!infrastructure::maintain(w,s->knowledge,s->sites,s->shelter_conditions,s->upkeep,p),"urgent survival");
        p.thirst=0;stock.stone=0;
        check(!infrastructure::maintain(w,s->knowledge,s->sites,s->shelter_conditions,s->upkeep,p),"no materials");
        stock.stone=5;
        check(infrastructure::maintain(w,s->knowledge,s->sites,s->shelter_conditions,s->upkeep,p),"paid local upkeep");
        check(c.remaining==85&&stock.wood==4&&stock.stone==4&&p.action==Action::maintain,"one repair, one action");
        check(s->upkeep.last_worker[construction::hut]==1,"actual responsible worker");
        check(s->upkeep.roles[construction::hut].manager==1,"actual first repair establishes responsibility");
        check(!infrastructure::maintain(w,s->knowledge,s->sites,s->shelter_conditions,s->upkeep,p),"no double action");
        check(infrastructure::valid_upkeep(w,s->upkeep,s->shelter_conditions),"provenance");
        // Explicit adult fixture with real same-tick teacher and local observation.
        w.descendant_count=1;w.next_citizen_id=4;
        auto& learner=w.descendants[0];learner.id=3;learner.parent1=1;learner.parent2=2;
        // Age the fixture before assigning an adult birth; retain valid hut wear.
        w.tick+=20*ticks_per_year;
        check(infrastructure::sync_shelters(s->shelter_conditions,s->sites,w.tick),"long unattended ruin");
        check(c.remaining==0,"neglected hut actually ruins");
        // Separate controlled service fixture, not a resurrection in runtime.
        w.tick=21*ticks_per_year+41;
        hut.finished=w.tick-25*infrastructure::wear_interval;
        hut.started=hut.finished-40;hut.last_work=hut.finished;
        c={};s->upkeep={};
        check(infrastructure::sync_shelters(s->shelter_conditions,s->sites,w.tick),"fresh test condition");
        learner.birth_tick=1;learner.x=p.x;learner.y=p.y;learner.purpose=Purpose::builder;
        p.action=Action::idle;
        check(!infrastructure::maintain(w,s->knowledge,s->sites,s->shelter_conditions,s->upkeep,learner),"no inherited training");
        check(infrastructure::maintain(w,s->knowledge,s->sites,s->shelter_conditions,s->upkeep,p),"teacher repairs");
        check(infrastructure::maintain(w,s->knowledge,s->sites,s->shelter_conditions,s->upkeep,learner),"observed same-tile lesson");
        check(learner.maintenance_learned&&learner.action==Action::learn_maintenance,"learner spends action");
        check(!infrastructure::maintain(w,s->knowledge,s->sites,s->shelter_conditions,s->upkeep,learner),"no work in lesson action");
        ++w.tick;learner.action=Action::idle;
        check(infrastructure::maintain(w,s->knowledge,s->sites,s->shelter_conditions,s->upkeep,learner),"trained mortal repairs");
        check(s->upkeep.last_worker[construction::hut]==3,"mortal repair attributed");
        auto& role=s->upkeep.roles[construction::hut];
        check(role.manager==1&&role.assignments==1,"helper does not displace manager");
        s->knowledge.known[0]=0;
        infrastructure::reconcile_roles(w,s->knowledge,s->sites,s->shelter_conditions,s->upkeep.roles);
        check(!role.manager&&role.vacancies==1,"loss of qualification creates vacancy");
        check(observed.last.event==career::position::Event::qualification_lost&&observed.last.pixel_id==1&&observed.last.vacancies==1,"actual knowledge-loss departure receipt");
        // Age until a real maintenance task is needed; succession is earned by repair.
        w.tick+=20*infrastructure::wear_interval;
        check(infrastructure::sync_shelters(s->shelter_conditions,s->sites,w.tick),"new wear creates work");
        learner.action=Action::idle;
        check(infrastructure::maintain(w,s->knowledge,s->sites,s->shelter_conditions,s->upkeep,learner),"qualified successor repairs");
        check(role.manager==3&&role.assignments==2&&role.vacancies==1,"career registry vacancy filled by actual mortal repair");
        check(observed.last.event==career::position::Event::appointed&&observed.last.pixel_id==3&&observed.last.since==role.since&&observed.last.building_id==hut.started,"actual appointment receipt");
        check(!infrastructure::accept_responsibility(w,s->knowledge,s->sites,s->shelter_conditions,s->upkeep.roles,construction::hut,learner),
              "career registry prevents duplicate appointment");
        check(infrastructure::valid_responsibilities(w,s->knowledge,s->sites,s->shelter_conditions,s->upkeep.roles),"valid role accounting");
        // Death releases responsibility without losing repair provenance.
        auto departed=std::make_unique<integrated::State>(*s);
        auto& dw=departed->world;
        dw.descendants[0].health=0;
        archive_death(dw,dw.descendants[0],DeathCause::starvation);
        dw.descendants[0]=Citizen{};dw.descendant_count=0;
        infrastructure::reconcile_roles(dw,departed->knowledge,departed->sites,departed->shelter_conditions,departed->upkeep.roles);
        check(!departed->upkeep.roles[construction::hut].manager&&departed->upkeep.roles[construction::hut].vacancies==2,"death releases role");
        check(observed.last.event==career::position::Event::death&&observed.last.pixel_id==3&&observed.last.since==role.since,"death releases actual career position");
        check(infrastructure::valid_upkeep(dw,departed->upkeep,departed->shelter_conditions),"deceased worker retained in repair record");
        // Absence is measured from the manager's presence, not a helper's last repair.
        auto away=std::make_unique<integrated::State>(*s);
        away->world.descendants[0].x=static_cast<std::uint16_t>((learner.x+20)%width);
        away->world.tick+=infrastructure::wear_interval;
        infrastructure::reconcile_roles(away->world,away->knowledge,away->sites,away->shelter_conditions,away->upkeep.roles);
        check(!away->upkeep.roles[construction::hut].manager,"sustained absence opens vacancy");
        check(observed.last.event==career::position::Event::absence,"actual sustained departure receipt");
        check(infrastructure::valid_upkeep(w,s->upkeep,s->shelter_conditions),"mortal provenance");
        career::position::sink=nullptr;career::position::context=nullptr;
        auto a=std::make_unique<integrated::Simulation>();
        check(a->restore(*s,{}),"restore controlled fixture");
        namespace cp=storage::integrated_checkpoint;
        const auto bytes=cp::encode(*a,1);auto b=cp::decode(bytes);
        check(b.simulation&&cp::encode(*b.simulation,1)==bytes,"exact upkeep codec");
        for(unsigned i=0;i<120;++i)check(a->step(60)&&b.simulation->step(60),"replay");
        check(cp::encode(*a,2)==cp::encode(*b.simulation,2),"deterministic upkeep continuation");
        s->upkeep.last_worker[construction::hut]=0;
        check(!integrated::valid(*s),"missing repair identity refused");
        std::cout<<"PASS building upkeep cost, qualification, labor and checkpoint replay\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
