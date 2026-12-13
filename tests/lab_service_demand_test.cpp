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
#include <vector>
using namespace genesis;
namespace med=injury::medical;
namespace wounds=injury::runtime;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct Evidence {
    std::vector<wounds::Evidence> rows;
    static bool collect(void* ctx,const wounds::Evidence& row) noexcept {
        try{static_cast<Evidence*>(ctx)->rows.push_back(row);return true;}catch(...){return false;}
    }
    Evidence(){wounds::sink=collect;wounds::context=this;}
    ~Evidence(){wounds::sink=nullptr;wounds::context=nullptr;}
};
static void add_wound(integrated::State& s,Citizen& patient,unsigned damage,unsigned raw,
                      std::uint64_t low,bool aid_success){
    auto& w=s.world;
    const auto hit=injury::resolve({injury::Source::accident,patient.health,damage,false,false});
    std::uint64_t event=low;
    for(;event<low+10000;++event){
        const auto e=injury::admit_episode(patient.id,event,w.tick,hit,raw,wounds::natural_row,0,wounds::rule);
        auto aided=e;aided.rule=wounds::first_aid_rule;
        if(injury::assessment_face(w.seed,e)>=e.winning_faces&&
           (!aid_success||injury::assessment_face(w.seed,aided)<
               injury::recovery_policy(wounds::first_aid_row,e.severity).winning_faces))break;
    }
    check(event<low+10000,"could not find actual deterministic failed natural roll");
    check(wounds::Admit{s.wounds}(w,patient,event,hit,raw),"admit real controlled injury");
    patient.health=static_cast<std::uint8_t>(hit.health_after);
}
static std::unique_ptr<integrated::State> fixture(std::uint64_t seed,Evidence& evidence){
    auto s=std::make_unique<integrated::State>();
    auto& w=s->world;initialize(w,seed);w.tick=20*ticks_per_year;
    w.descendant_count=2;w.next_citizen_id=5;
    for(unsigned i=0;i<2;++i){
        auto& c=w.descendants[i];c=Citizen{};c.id=i+3;c.birth_tick=1;c.x=10;c.y=10;
        c.health=100;c.personality.fill(50);c.birth_personality=c.personality;
    }
    auto& worker=w.descendants[0];auto& patient=w.descendants[1];
    auto* h=discovery::insert_holder(s->knowledge,worker.id);
    check(h!=nullptr,"real holder");h->community=0;
    s->knowledge.community_count=1;s->knowledge.communities[0].id=7;
    for(auto tech:{discovery::stone_tools,discovery::shelter,discovery::wound_care}){
        h->known=h->known|discovery::tech_bit(tech);
        auto* annual=discovery::reserve_annual(s->knowledge,0,tech);
        check(annual!=nullptr,"retained personal technology");annual->level=annual->historical_max=1;
    }
    add_wound(*s,patient,30,700,1,true);
    add_wound(*s,patient,10,600,10001,false);
    auto& ledger=s->wounds.patients.front();
    w.tick=std::max(ledger.active[0].due,ledger.active[1].due);
    check(wounds::finish(s->wounds,w)&&patient.permanent_wound_points==40&&
          patient.health==60&&wounds::valid(s->wounds,w),"actual natural failures have permanent summary");
    check(evidence.rows.size()>=4,"real admission and assessment evidence");
    s->knowledge.last_opportunity=w.tick; // isolate the two actual service offers
    const auto tile=construction::location(worker);
    for(auto& t:w.tiles){t.wood=0;t.stone=0;t.food=0;t.water=0;}
    w.tiles[tile].wood=4;w.tiles[tile].stone=4;
    auto& hut=s->sites.sites[construction::hut];hut.stage=construction::Stage::complete;
    hut.tile=tile;hut.started=w.tick-41;hut.finished=hut.last_work=w.tick-1;hut.work=40;
    auto& condition=s->shelter_conditions[construction::hut];
    check(infrastructure::initialize(condition,hut)&&infrastructure::damage(condition,hut,20),"actual hut damage");
    return s;
}
static void paid_medical(integrated::State& s,Evidence& evidence,unsigned level=1){
    auto& w=s.world;auto& worker=w.descendants[0];auto& patient=w.descendants[1];
    const auto tile=construction::location(worker);
    const auto wood=w.tiles[tile].wood;
    auto* learned=discovery::reserve_annual(s.knowledge,0,discovery::wound_care);
    check(learned!=nullptr,"actual retained wound care");
    learned->level=learned->historical_max=level;
    work_accident::Capture hazard;
    const auto planned=med::offer(s.wounds,w,s.knowledge,worker,nullptr);
    check(planned.patient==patient.id&&planned.pressure==4000&&planned.released_permanent==30&&
          patient.permanent_wound_points==40&&w.tiles[tile].wood==wood&&
          planned.next.care_level==level&&planned.next.winning_faces==std::min(999u,300u+10*level),
          "read-only medical demand from paid-eligible wounds");
    const auto before=evidence.rows.size();
    check(med::treat(s.wounds,w,s.knowledge,worker,nullptr)&&
          patient.health==60&&patient.permanent_wound_points==10&&w.tiles[tile].wood==wood-1&&
          worker.career_time.ticks[career::work_time::index(9)]==1&&hazard.pending().work.size()==1&&
          evidence.rows.size()==before+1&&evidence.rows.back().kind==wounds::Kind::treated,
          "failed wound enters paid treatment without healing or stale permanent summary");
    worker.action=Action::idle;
    check(!med::treat(s.wounds,w,s.knowledge,worker,nullptr)&&w.tiles[tile].wood==wood-1,
          "no duplicate paid service");
    ++w.tick;
    check(wounds::valid(s.wounds,w),"actual treated state must survive checkpoint validation");
    const auto bytes=storage::injury_registry::encode(s.wounds,w);
    storage::Writer person_bytes;storage::lab_biology::citizen_fields(person_bytes,patient);
    Citizen restored{};storage::Reader person_reader{person_bytes.bytes,0,person_bytes.bytes.size()};
    storage::lab_biology::citizen_fields(person_reader,restored);
    check(person_reader.pos==person_reader.limit&&restored.health==60&&restored.permanent_wound_points==10,
          "actual citizen codec retains unresolved damage and permanent summary");
    patient=restored;s.wounds=storage::injury_registry::decode(bytes,w);
    check(storage::injury_registry::encode(s.wounds,w)==bytes,"actual injury registry checkpoint roundtrip");
    const auto healed=s.wounds.patients.front().active.front();
    check(healed.care_level==level&&healed.winning_faces==std::min(999u,300u+10*level),
          "paid level and bounded chance survive checkpoint");
    learned->level=0;
    check(wounds::valid(s.wounds,w),"knowledge loss cannot alter a funded treatment");
    w.tick=healed.due;
    check(wounds::finish(s.wounds,w)&&patient.health==90&&patient.permanent_wound_points==10&&
          wounds::valid(s.wounds,w),"subsequent actual assessment heals only the treated wound");
}
int main(){
    try{
        Evidence evidence;
        auto s=fixture(47,evidence);
        auto& w=s->world;auto& worker=w.descendants[0];
        const auto tile=construction::location(worker);
        {
            work_accident::Capture hazard;
            auto repair=infrastructure::maintenance_offer(w,s->knowledge,s->sites,s->shelter_conditions,worker);
            check(repair.slot==construction::hut&&repair.pressure==2000,"actual repair pressure");
            auto saved=w.tiles[tile].stone;w.tiles[tile].stone=0;
            check(!infrastructure::maintenance_offer(w,s->knowledge,s->sites,s->shelter_conditions,worker).pressure,
                  "unfunded repair is not a vacancy");
            w.tiles[tile].stone=saved;
        }
        // Execute the actual shared live scheduler with two genuine services.
        // Search seeds only in a deterministic controlled fixture; both
        // observed choices must match the common D100 policy.
        bool chose_med=false,chose_repair=false;
        for(unsigned seed=1;seed<=30&&!(chose_med&&chose_repair);++seed){
            auto trial=fixture(seed,evidence);
            auto& tw=trial->world;auto& c=tw.descendants[0];
            work_accident::Capture hazard;project_labor::Scope projects;
            const auto a=med::offer(trial->wounds,tw,trial->knowledge,c,nullptr);
            const auto b=infrastructure::maintenance_offer(tw,trial->knowledge,trial->sites,trial->shelter_conditions,c);
            std::array<career::LocalWorkOffer,8> offers{};
            offers[6]={a.pressure,50,100,true};
            offers[7]={b.pressure,50,100,true};
            const auto expected=career::choose_local_work(offers,tw.seed,c.id,tw.tick+1,
                UINT64_C(0x464f4f4443415245));
            livestock::Work policy{{trial->knowledge,trial->sites,trial->reserve,trial->farms,trial->home,43200},
                 trial->wild,trial->animals};
            policy.wounds=&trial->wounds;policy.conditions=&trial->shelter_conditions;policy.upkeep=&trial->upkeep;
            check(policy(tw,c)&&hazard.pending().work.size()==1,"one actual chosen service");
            if(expected==6){
                check(c.action==Action::care&&hazard.pending().work.front().role==9,"shared selector chose medical service");
                chose_med=true;
            }else{
                check(expected==7&&c.action==Action::maintain&&hazard.pending().work.front().role==1&&
                      trial->shelter_conditions[construction::hut].remaining==90,"shared selector chose real repair");
                chose_repair=true;
            }
        }
        check(chose_med&&chose_repair,"both pressure-weighted scheduler alternatives available");
        {
            auto blocked=fixture(48,evidence);auto& bw=blocked->world;auto& c=bw.descendants[0];
            bw.surface_rules=physical_surface_rules_id;
            for(auto& ground:bw.tiles){ground.surface=Surface::ocean;ground.water_body_id=1;}
            const auto from=construction::location(c);const unsigned to=from+2;
            bw.tiles[from].surface=bw.tiles[to].surface=Surface::land;
            bw.tiles[from].water_body_id=bw.tiles[to].water_body_id=0;
            bw.tiles[to].wood=bw.tiles[to].stone=4;
            blocked->sites.sites[construction::hut].tile=to;
            work_accident::Capture hazard;
            check(!infrastructure::maintenance_offer(bw,blocked->knowledge,blocked->sites,
                  blocked->shelter_conditions,c).pressure&&
                  !infrastructure::maintain(bw,blocked->knowledge,blocked->sites,blocked->shelter_conditions,blocked->upkeep,c)&&
                  c.action==Action::idle&&construction::location(c)==from&&hazard.pending().work.empty()&&
                  bw.tiles[to].wood==4,"blocked path cannot reserve a phantom repair action");
            bw.tiles[from+1].surface=Surface::land;bw.tiles[from+1].water_body_id=0;
            check(infrastructure::maintenance_offer(bw,blocked->knowledge,blocked->sites,
                  blocked->shelter_conditions,c).pressure==2000&&
                  infrastructure::maintain(bw,blocked->knowledge,blocked->sites,blocked->shelter_conditions,blocked->upkeep,c)&&
                  c.action==Action::move&&construction::location(c)==from+1&&hazard.pending().work.empty()&&
                  bw.tiles[to].wood==4,"real journey uses a movement action without paid work");
        }
        {
            auto urgent=fixture(49,evidence);auto& uw=urgent->world;auto& c=uw.descendants[0];
            add_wound(*urgent,uw.descendants[1],20,600,20001,false);
            work_accident::Capture hazard;project_labor::Scope projects;
            check(med::offer(urgent->wounds,uw,urgent->knowledge,c,nullptr).health==40&&
                  infrastructure::maintenance_offer(uw,urgent->knowledge,urgent->sites,
                    urgent->shelter_conditions,c).pressure==2000,"real competing urgent and repair offers");
            livestock::Work policy{{urgent->knowledge,urgent->sites,urgent->reserve,urgent->farms,urgent->home,43200},
                 urgent->wild,urgent->animals};
            policy.wounds=&urgent->wounds;policy.conditions=&urgent->shelter_conditions;policy.upkeep=&urgent->upkeep;
            check(policy(uw,c)&&c.action==Action::care&&hazard.pending().work.size()==1&&
                  hazard.pending().work.front().role==9&&urgent->shelter_conditions[construction::hut].remaining==80,
                  "urgent medical need is preserved over discretionary repair");
        }
        paid_medical(*s,evidence);
        for(unsigned level=2;level<=5;++level){
            auto candidate=fixture(47,evidence);
            paid_medical(*candidate,evidence,level);
        }
        for(unsigned severity=1;severity<=10;++severity)
            for(unsigned level=1;level<=5;++level){
                const auto base=injury::recovery_policy(wounds::first_aid_row,severity);
                const auto actual=wounds::first_aid_policy(severity,level);
                check(actual.winning_faces==std::min(999u,base.winning_faces+10*level)&&
                      actual.winning_faces>0&&actual.winning_faces<1000&&
                      actual.duration_ticks==base.duration_ticks,
                      "all actual D1000 levels preserve both outcomes");
            }
        const auto saturated=wounds::first_aid_policy(1,5);
        const auto opportunity=injury::recovery_opportunity(99,1,saturated.duration_ticks,saturated);
        const auto failed=injury::resolve_recovery(opportunity,999);
        const auto success=injury::resolve_recovery(opportunity,998);
        check(failed.valid&&!failed.success&&failed.health_after==99&&
              success.valid&&success.success&&success.health_after==100,
              "highest treatment level cannot guarantee even a minor wound recovers");
        std::cout<<"PASS actual medical and repair demand, shared scheduler, failed wound retry and paid integrity\n";
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
