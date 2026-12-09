#define PG_LAB_WILDLIFE_FATALITY_EXPERIMENT
#define PG_LAB_PREDATOR_RUNTIME_EXPERIMENT
#include "../tools/lab_full_profile.hpp"
#include "../core/integrated_world.hpp"
#include "../core/injury_episode_transaction.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace runtime=hazards::runtime;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct Capture {
    runtime::Receipt receipt{};unsigned count{};bool admit=true;
    static bool collect(void* context,const runtime::Receipt& r) noexcept {
        auto& self=*static_cast<Capture*>(context);
        self.receipt=r;++self.count;return self.admit;
    }
};
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        auto wild=std::make_unique<wildlife::Wildlife>();
        auto proof=std::make_unique<hazard_death::WildlifeFatalities>();
        w->descendant_count=1;w->next_citizen_id=4;
        auto& c=w->descendants[0];c.id=3;c.birth_tick=1;c.parent1=1;c.parent2=2;
        c.x=10;c.y=10;c.health=1;c.personality.fill(50);
        const auto tile=std::size_t(c.y)*width+c.x;
        wild->tiles[tile].count[wildlife::bear]=64;
        // Search deterministic fixture seeds, never force an outcome in the engine.
        bool found=false;
        for(unsigned seed=1;seed<100000&&!found;++seed){
            w->seed=seed;
            for(unsigned j=1;j<=runtime::slots;++j){
                w->tick=20*ticks_per_year+j*runtime::interval;
                if(!runtime::scheduled(seed,c.id,w->tick))continue;
                auto rng=runtime::event_rng(seed,c.id,w->tick);
                const auto r=runtime::resolve(c,wild->tiles[tile],w->tick,w->tick*descendant_capacity+1,rng);
                found=r.outcome==unsigned(hazards::Outcome::fatal);break;
            }
        }
        check(found,"deterministic fatal fixture");
        unsigned scheduled=0;
        for(unsigned j=1;j<=runtime::slots;++j)
            scheduled+=runtime::scheduled(w->seed,c.id,20*ticks_per_year+j*runtime::interval);
        check(scheduled==1,"one annual scheduled opportunity");
        Capture observed{};runtime::sink=Capture::collect;runtime::context=&observed;
        founder_policy::Sanctuary eden{10,10,1,1};
        check(runtime::Wilderness{*wild,&eden}(*w,*proof,false)&&!observed.count&&c.health==1,"Eden excluded");
        wild->developed[tile]=1;
        check(runtime::Wilderness{*wild,nullptr}(*w,*proof,false)&&!observed.count,"developed land excluded");
        wild->developed[tile]=0;
        observed.admit=false;
        check(!runtime::Wilderness{*wild,nullptr}(*w,*proof,false)&&c.health==1&&!proof->has(0),
              "receipt refusal before damage");
        observed.admit=true;
        const auto before=w->streams[research].state;
        check(runtime::Wilderness{*wild,nullptr}(*w,*proof,false)&&proof->matches(*w,0)&&!c.health,
              "actual local predator exposure causes verified fatality");
        check(observed.receipt.applied_damage==1&&observed.receipt.gate<64&&
              wild->tiles[tile].count[wildlife::bear]==64&&w->streams[research].state==before,
              "record actual gate, conserved wildlife and isolated dice");
        check(update_mortality(*w,NoRecoveryBonus{},ExistingOldAge{},false,nullptr,proof.get())&&
              w->archive_count==1&&w->archive[0].cause==DeathCause::wildlife,
              "shared mortality archives runtime encounter");
        // New disposable fixture: find a real nonfatal encounter, then
        // verify that the actual source face reaches the wound admission.
        initialize(*w,42);w->descendant_count=1;w->next_citizen_id=4;
        c.id=3;c.birth_tick=1;c.parent1=1;c.parent2=2;
        c.x=10;c.y=10;c.health=100;c.personality.fill(50);
        found=false;
        for(unsigned seed=1;seed<100000&&!found;++seed){
            w->seed=seed;
            for(unsigned j=1;j<=runtime::slots;++j){
                w->tick=20*ticks_per_year+j*runtime::interval;
                if(!runtime::scheduled(seed,c.id,w->tick))continue;
                auto rng=runtime::event_rng(seed,c.id,w->tick);
                const auto r=runtime::resolve(c,wild->tiles[tile],w->tick,w->tick*descendant_capacity+1,rng);
                found=r.applied_damage&&r.health_after;break;
            }
        }
        check(found,"deterministic nonfatal encounter");
        auto fresh=std::make_unique<hazard_death::WildlifeFatalities>();
        injury::WoundLedger<2> ledger{};injury::RecoveryRow row{};row.fill({20,500});
        unsigned admissions=0;
        const auto reserve=[&](const injury::RecoveryEpisode& e) noexcept {
            ++admissions;return e.severity==observed.receipt.severity();
        };
        const auto admit=[&](const World& world,const Citizen& patient,std::uint64_t id,
                             const injury::Receipt& hit,unsigned raw) noexcept {
            return injury::WoundAdmission<2,decltype(reserve)>{ledger,raw,0,1,row,reserve}
                (world,patient,id,hit);
        };
        check(runtime::Wilderness{*wild,nullptr}(*w,*fresh,false,admit)&&
              admissions==1&&ledger.count==1&&!fresh->has(0)&&
              ledger.active[0].event==observed.receipt.event&&
              ledger.active[0].wound_points==observed.receipt.applied_damage&&
              c.health==observed.receipt.health_after,"real encounter feeds wound ledger");
        runtime::sink=nullptr;runtime::context=nullptr;
        std::cout<<"PASS annual local predator exposure, protected scopes, actual dice and fatality owner\n";
        return 0;
    }catch(const std::exception& e){runtime::sink=nullptr;runtime::context=nullptr;
        std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
