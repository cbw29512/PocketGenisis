#define PG_STONE_TOOL_BENEFIT_PROBE
#define PG_INFANT_CARE_PROBE
#include "../storage/integrated_checkpoint.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace t=construction::tools;
namespace cp=storage::integrated_checkpoint;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        t::Tool tool{};std::uint16_t stone=5;
        check(t::work(tool,stone,3,20,false)==1&&stone==5&&!tool.crafted,"knowledge required");
        unsigned done=0,actions=0;
        while(done<40){done+=t::work(tool,stone,done,40,true);++actions;}
        check(actions==33&&stone==4&&tool.crafted==1&&tool.assisted==8&&!tool.remaining,
              "forty work units cost thirty-three actions including crafting");
        check(t::valid(tool),"durability reconciliation");
        const auto saved=t::labor(done,tool.crafted,tool.assisted);
        check(saved.valid&&saved.manual_actions==40&&saved.paid_actions==33&&
              saved.saved==7&&!saved.extra,"net labor replacement after paid crafting");
        const auto setup=t::labor(3,1,0);
        check(setup.valid&&setup.paid_actions==4&&setup.extra==1&&!setup.saved&&
              !t::labor(1,0,1).valid,"setup cost and invalid assisted work");
        stone=0;
        check(t::work(tool,stone,3,20,true)==1,"no free replacement");
        stone=1;
        check(t::work(tool,stone,3,20,true)==0&&stone==0&&tool.remaining==8,
              "replacement spends separate action and stone");
        check(t::work(tool,stone,19,20,true)==1&&tool.remaining==8,"no unnecessary bonus or overshoot");
        auto sim=std::make_unique<integrated::Simulation>();
        check(sim->create(42),"create disposable world");
        for(unsigned i=0;i<3600;++i)check(sim->step(60),"natural initial run");
        // Explicit nonzero-state persistence fixture; not natural progression evidence.
        auto state=std::make_unique<integrated::State>(sim->state());
        state->sites.implements[0]=tool;
        auto fixture=std::make_unique<integrated::Simulation>();
        check(fixture->restore(*state,sim->observation()),"qualified tool ledger fixture");
        const auto bytes=cp::encode(*fixture,1);
        auto decoded=cp::decode(bytes);
        // Rules IDs are profile-derived and include physical-surface semantics.
        // Compare to the compiled profile instead of a stale numeric literal.
        check(decoded.simulation&&decoded.source_rules==cp::rules&&
              cp::encode(*decoded.simulation,1)==bytes,
              "versioned inventory and lifetime work roundtrip");
        for(unsigned i=0;i<120;++i)check(fixture->step(60)&&decoded.simulation->step(60),"replay");
        check(cp::encode(*fixture,2)==cp::encode(*decoded.simulation,2),"exact deterministic continuation");
        auto old=bytes;old[4]=1;old[5]=0;
        const auto crc=storage::crc32(old,old.size()-4);
        for(unsigned i=0;i<4;++i)old[old.size()-4+i]=static_cast<std::uint8_t>(crc>>(8*i));
        check(!cp::decode(old).simulation,"old format refused, not silently migrated");
        state->sites.implements[0].remaining=9;
        check(!integrated::valid(*state),"invalid tool rejected");
        std::cout<<"PASS stone tool benefit, wear, real cost and isolated checkpoint replay\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
