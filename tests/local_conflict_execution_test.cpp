#define PG_LAB_WILDLIFE_FATALITY_EXPERIMENT
#define PG_LAB_SHARED_HAZARD_EXPERIMENT
#include "../tools/lab_full_profile.hpp"
#include "../core/integrated_world.hpp"
#include "../tools/lab_conflict_evidence.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "local_conflict_peace_preflight_cases.hpp"
#endif
#include <filesystem>
#include <fstream>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace conflict=local_conflict;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(int argc,char** argv){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        w->tick=20*ticks_per_year;w->descendant_count=3;w->next_citizen_id=6;
        for(unsigned i=0;i<3;++i){
            auto& c=w->descendants[i];c.id=3+i;c.birth_tick=1;
            c.parent1=1;c.parent2=2;c.x=i<2?10:11;c.y=10;
            c.health=i<2?10:83;c.thirst=25;c.personality.fill(50);
        }
        w->tiles[10*width+10].water=1;
        w->pregnancy_count=1;w->pregnancies[0]={3,4,w->tick+gestation_ticks};
        const conflict::PhysicalPolicy policy{{500,{30,30,30}},500,100};
        const std::array<bool,conflict::count> confront{{false,false,true}};
        const std::array<bool,conflict::count> retreat{{true,false,false}};
        const auto only_confront=[&](const World&,conflict::Pair,std::uint64_t) noexcept {
            return confront;
        };
        auto phase=std::make_unique<conflict::Phase>();
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        // Real mutually chosen negotiation uses a single movement action.
        // Existing physical stock and both health values must survive.
        const std::array<bool,conflict::count> negotiate{{false,true,false}};
        auto peaceful_world=std::make_unique<World>(*w);
        bool yielded=false;
        for(unsigned seed=1;seed<10000&&!yielded;++seed){
            peaceful_world->seed=seed;
            check(conflict::discover_pairs(*peaceful_world,phase->pairs,nullptr,[&](auto p) noexcept {
                conflict::EncounterReceipt r{};
                if(!conflict::plan_encounter(*peaceful_world,p,policy,negotiate,negotiate,nullptr,r))return false;
                yielded=r.peace.kind==conflict::Peace::negotiated_yield;
                return true;
            }),"negotiation proposal");
        }
        check(yielded,"mutual negotiation has actual movement plan");
        bool peaceful_fatality=false;
        const auto only_negotiate=[&](const World&,conflict::Pair,std::uint64_t) noexcept {return negotiate;};
        check(conflict::execute_phase(*peaceful_world,*phase,policy,nullptr,only_negotiate,
              [](const auto*,std::size_t) noexcept{return true;},peaceful_fatality)&&!peaceful_fatality&&
              phase->size==1&&phase->receipts[0].peace.kind==conflict::Peace::negotiated_yield,
              "commit negotiated yielding through existing movement owner");
        const auto* mover=live_citizen(*peaceful_world,phase->receipts[0].peace.mover);
        check(mover&&mover->action==Action::move&&
              peaceful_world->tiles[10*width+10].water==1&&!peaceful_world->archive_count,
              "peace consumes action but no imaginary water or injury");
        phase->last_tick=0;phase->size=0;
        // The same pair now contests one real food portion.
        *peaceful_world=*w;
        peaceful_world->tiles[10*width+10].food=1;
        for(unsigned i=0;i<2;++i){
            peaceful_world->descendants[i].thirst=0;
            peaceful_world->descendants[i].hunger=25+i;
        }
        bool food_agreement=false;
        conflict::EncounterReceipt food_receipt{};
        for(unsigned seed=1;seed<10000&&!food_agreement;++seed){
            peaceful_world->seed=seed;
            check(conflict::discover_pairs(*peaceful_world,phase->pairs,nullptr,[&](auto p) noexcept {
                conflict::EncounterReceipt r{};
                if(!conflict::plan_encounter(*peaceful_world,p,policy,negotiate,negotiate,nullptr,r))return false;
                food_agreement=r.peace.food_recipient==4;
                if(food_agreement)food_receipt=r;
                return true;
            }),"food negotiation proposal");
        }
        check(food_agreement,"actual one-portion food agreement available");
        conflict::test::verify_precommit(*peaceful_world,food_receipt);
        const auto source_tile=10*width+10;
        // Simulate a changed source stock between the scheduled proposal
        // and the evidence reservation. No participant may move or spend
        // a need/action when the final physical handoff cannot execute.
        check(!conflict::execute_phase(*peaceful_world,*phase,policy,nullptr,only_negotiate,
              [&](const auto*,std::size_t) noexcept {
                  peaceful_world->tiles[source_tile].food=0;
                  return true;
              },peaceful_fatality)&&!phase->last_tick&&
              peaceful_world->descendants[0].action==Action::idle&&
              peaceful_world->descendants[1].action==Action::idle&&
              peaceful_world->descendants[1].hunger==26,
              "late changed food stock must fail before any yielding move");
        peaceful_world->tiles[source_tile].food=1;
        // A reservation callback cannot swap the permitted personality
        // responses after planning. Both the mover and food must remain
        // untouched on this exact-tick refusal.
        check(!conflict::execute_phase(*peaceful_world,*phase,policy,nullptr,only_negotiate,
              [&](const auto*,std::size_t n) noexcept {
                  if(n)phase->receipts[0].actor_available=confront;
                  return true;
              },peaceful_fatality)&&!phase->last_tick&&
              peaceful_world->descendants[0].action==Action::idle&&
              peaceful_world->descendants[1].action==Action::idle&&
              peaceful_world->tiles[source_tile].food==1&&
              peaceful_world->descendants[1].hunger==26,
              "forged availability from evidence reservation mutated the real encounter");
        // Altering the claimant count cannot turn the real two-person
        // ranked group into a fabricated three-person conflict.
        check(!conflict::execute_phase(*peaceful_world,*phase,policy,nullptr,only_negotiate,
              [&](const auto*,std::size_t n) noexcept {
                  if(n)++phase->receipts[0].pair.claimant_count;
                  return true;
              },peaceful_fatality)&&!phase->last_tick&&
              peaceful_world->descendants[0].action==Action::idle&&
              peaceful_world->descendants[1].action==Action::idle&&
              peaceful_world->tiles[source_tile].food==1,
              "forged claimant group authorized physical conflict movement");
        check(conflict::execute_phase(*peaceful_world,*phase,policy,nullptr,only_negotiate,
              [](const auto*,std::size_t) noexcept{return true;},peaceful_fatality)&&!peaceful_fatality&&
              peaceful_world->descendants[1].hunger==14&&peaceful_world->descendants[1].action==Action::eat&&
              peaceful_world->descendants[0].action==Action::move&&
              peaceful_world->tiles[10*width+10].food==0&&
              peaceful_world->tiles[10*width+10].water==1,
              "negotiated food consumes exactly one existing portion through ordinary need owner");
        phase->last_tick=0;phase->size=0;
#endif
        conflict::EncounterReceipt lethal{};
        bool found=false,miss=false,escaped=false;
        for(unsigned seed=1;seed<10000&&(!found||!miss||!escaped);++seed){
            w->seed=seed;
            check(conflict::discover_pairs(*w,phase->pairs,nullptr,[&](auto p) noexcept {
                conflict::EncounterReceipt r{};
                if(!conflict::plan_encounter(*w,p,policy,confront,confront,nullptr,r))return false;
                if(r.disposition==conflict::Disposition::fatal){lethal=r;found=true;}
                if(r.disposition==conflict::Disposition::missed)miss=true;
                if(r.disposition==conflict::Disposition::escalation_missed)escaped=true;
                return true;
            }),"real pair proposal");
        }
        check(found&&miss&&escaped,"actual lethal, missed and non-escalation draws");
        // Locate the exact seeded lethal case again (no forced dice).
        for(unsigned seed=1;seed<10000;++seed){
            w->seed=seed;bool match=false;
            check(conflict::discover_pairs(*w,phase->pairs,nullptr,[&](auto p) noexcept {
                conflict::EncounterReceipt r{};
                if(!conflict::plan_encounter(*w,p,policy,confront,confront,nullptr,r))return false;
                if(r.disposition==conflict::Disposition::fatal){lethal=r;match=true;}
                return true;
            }),"replay proposal");
            if(match)break;
        }
        conflict::EncounterReceipt peaceful{};
        check(conflict::plan_encounter(*w,lethal.pair,policy,confront,retreat,nullptr,peaceful)&&
              peaceful.disposition==conflict::Disposition::non_escalating&&!peaceful.damage&&
              peaceful.escalation_roll==conflict::no_gate,"counterparty retreat prevents escalation");
        conflict::EncounterReceipt blocked{};
        check(conflict::plan_encounter(*w,lethal.pair,policy,confront,{},nullptr,blocked)&&
              blocked.disposition==conflict::Disposition::blocked&&!blocked.damage&&
              blocked.actor_available==confront&&blocked.other_roll==conflict::no_choice_roll,
              "blocked response preserves eligibility without a physical draw");
        bool fatality=false;
        w->descendants[2].health=0;
        check(!conflict::execute_phase(*w,*phase,policy,nullptr,only_confront,
             [](const auto*,std::size_t) noexcept{return true;},fatality)&&
             !phase->last_tick&&!w->archive_count,"reject unfinished ordinary mortality");
        w->descendants[2].health=83;
        check(!conflict::execute_phase(*w,*phase,policy,nullptr,only_confront,
             [](const auto*,std::size_t) noexcept{return false;},fatality)&&
             !w->archive_count&&w->descendant_count==3&&!phase->last_tick,
             "evidence refusal precedes mutation");
        struct Directory {
            std::string path="/tmp/pg-conflict-evidence-XXXXXX";
            Directory(){if(!::mkdtemp(path.data()))throw std::runtime_error("mkdtemp failed");}
            ~Directory(){std::error_code error;std::filesystem::remove_all(path,error);}
        } directory;
        const auto prefix=directory.path+"/seed";
        lab::ConflictEvidence evidence(prefix);
        auto corrupt=lethal;corrupt.damage=0;
        check(!evidence.reserve(&corrupt,1),"corrupt injury receipt refused");
        // Blocked inputs must survive even though no decision is admitted.
        check(blocked.actor_need==25&&blocked.other_need==25&&
              blocked.other_traits[0]==50,"blocked raw inputs preserved");
        const auto streams=w->streams;
        unsigned rows=0;
        check(conflict::execute_phase(*w,*phase,policy,nullptr,only_confront,
             [&](const auto* r,std::size_t n) noexcept {
                 rows=unsigned(n);return n==1&&r[0].event==lethal.event&&
                    r[0].pair.other==lethal.pair.other&&r[0].damage==10&&
                    r[0].escalation_roll<policy.escalation_faces&&evidence.reserve(r,n);
             },fatality)&&fatality,"execute actual lethal encounter");
        check(!evidence.reserve(&lethal,1),"pending batch cannot be overwritten");
        evidence.flush();
        check(!evidence.reserve(&lethal,1),"already drained tick rejected");
        std::ifstream stream(prefix+".conflicts.csv");
        std::string heading,line,extra;
        check(bool(std::getline(stream,heading))&&bool(std::getline(stream,line))&&
              !std::getline(stream,extra)&&
              heading.find("actor_trait_0")!=std::string::npos&&
              heading.find("disposition")!=std::string::npos&&
              std::count(heading.begin(),heading.end(),',')==std::count(line.begin(),line.end(),',')&&
              line.substr(line.find_last_of(',')+1)=="5","one complete lethal CSV row");
        check(rows==1&&w->archive_count==1&&w->archive[0].cause==DeathCause::violence&&
              w->archive[0].citizen.id==lethal.pair.other&&w->descendant_count==2,
              "shared archive and accurate cause");
        check(!w->pregnancy_count&&w->lost_gestations==1&&
              w->descendants[1].id==5&&w->descendants[1].health==83&&
              w->tiles[10*width+10].water==1,"no extra aging, healing or stock debit");
        check(!conflict::execute_phase(*w,*phase,policy,nullptr,only_confront,
             [](const auto*,std::size_t) noexcept{return true;},fatality),
             "same tick cannot execute twice");
        for(std::size_t i=0;i<streams.size();++i)
            check(streams[i].state==w->streams[i].state,"shared streams untouched");
        if(argc==2){
            const std::string destination=argv[1];
            std::filesystem::copy_file(prefix+".conflicts.csv",destination+".conflicts.csv",
                std::filesystem::copy_options::overwrite_existing);
            std::ofstream meta(destination+".fixture");
            meta.exceptions(std::ios::badbit|std::ios::failbit);
            meta<<w->seed<<' '<<w->tick<<' '<<w->archive[0].citizen.id<<'\n';
        }
        std::cout<<"PASS conflict escalation, evidence reservation and shared mortality\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
