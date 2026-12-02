#include "../core/integrated_world.hpp"
#include "../storage/integrated_archive_retirement.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>
using namespace genesis;

// A synthetic in-memory index exercises the same contract as a future SD
// adapter, without opening files or introducing a second population validator.
struct FixtureIndex {
    std::uint64_t world_seed{};
    std::vector<DeathRecord> records;
    std::uint64_t seed() const noexcept {return world_seed;}
    std::uint64_t count() const noexcept {return records.size();}
    const DeathRecord* last() const noexcept {return records.empty()?nullptr:&records.back();}
    const DeathRecord* find(std::uint64_t id) const noexcept {
        if(id<3||id-3>=records.size())return nullptr;
        return &records[static_cast<std::size_t>(id-3)];
    }
    template<class Visit> bool visit(const Visit& visitor) const {
        for(const auto& d:records)if(!visitor(d))return false;
        return true;
    }
};
static void check(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
int main(){
    try{
        auto sim=std::make_unique<integrated::Simulation>();
        check(sim->create(42),"initial world admitted");
        auto state=std::make_unique<integrated::State>(sim->state());
        auto& w=state->world;
        state->cadence=60;state->laws=world_step::persistable_laws(state->cadence);w.tick=25*ticks_per_year;
        const auto adult=20*ticks_per_year;
        FixtureIndex index{w.seed,{}};
        // These are explicit test fixtures, not naturally simulated births.
        for(std::uint64_t id=3;id<579;++id){
            Citizen c{};c.id=id;c.parent1=1;c.parent2=2;c.birth_tick=1;
            c.health=0;c.thirst=100;
            index.records.push_back({c,adult+100,DeathCause::dehydration});
        }
        w.descendant_count=1;w.next_citizen_id=580;
        auto& child=w.descendants[0];
        child.id=579;child.parent1=3;child.parent2=4;child.birth_tick=adult;
        const auto validate=[&](const World& world){return storage::valid_history_view(world,index);};
        check(integrated::valid_with_population(*state,validate),"integrated boundary accepts verified external ancestry");
        check(!integrated::valid(*state),"legacy checkpoint validation must still refuse external identities");
        auto cache=storage::ReplayLineage::build(w,index);
        check(cache.valid(w)&&cache.reference_count()==2,"bounded lineage cache retains only needed archived parents");
        child.birth_tick=adult+101;
        check(!integrated::valid_with_population(*state,validate),"parent death before birth rejected");
        child.birth_tick=adult;
        child.id=578;
        check(!integrated::valid_with_population(*state,validate),"duplicate external identity rejected");
        child.id=579;
        ++w.next_citizen_id;
        check(!integrated::valid_with_population(*state,validate),"missing lifetime identity rejected");
        --w.next_citizen_id;
        ++index.world_seed;
        check(!integrated::valid_with_population(*state,validate),"foreign history rejected");
        --index.world_seed;
        check(integrated::valid_with_population(*state,validate),"valid fixture restored");
        auto advanced=storage::replay_integrated(*state,{},index,120,60);
        check(advanced->state().world.tick==w.tick+120,"integrated external replay advances");
        check(advanced->state().world.next_citizen_id>=580,"lifetime identities preserved");
        check(integrated::valid_with_population(advanced->state(),validate),"replayed world and ancestry valid");
        check(!advanced->step(60),"external owner cannot use legacy tick path");
        check(w.tick==25*ticks_per_year,"origin unchanged");
        namespace codec=storage::integrated_archive;
        storage::world_identity::Uuid entropy{};entropy[0]=42;
        const auto id=storage::world_identity::make(entropy,123,false);
        const auto bytes=codec::encode(id,advanced->state(),advanced->observation(),index,7);
        auto recovered=codec::decode(bytes,id,index);
        check(recovered.simulation&&recovered.generation==7&&recovered.prefix==576,"archive envelope decoded");
        check(codec::encode(id,recovered.simulation->state(),recovered.simulation->observation(),index,7)==bytes,
              "archive roundtrip exact bytes");
        auto foreign=id;foreign.uuid[0]^=1;
        check(!codec::decode(bytes,foreign,index).simulation,"same seed foreign UUID rejected");
        ++index.records[100].citizen.personality[0];
        check(!codec::decode(bytes,id,index).simulation,"same seed/count altered history rejected");
        --index.records[100].citizen.personality[0];
        auto corrupt=bytes;corrupt.back()^=1;
        check(!codec::decode(corrupt,id,index).simulation,"torn checkpoint rejected");
        auto prior=index;
        const auto retiring=prior.records.back();prior.records.pop_back();
        auto resident=std::make_unique<integrated::State>(advanced->state());
        // Insert the final external death at the head of the resident suffix.
        auto& rw=resident->world;
        check(rw.archive_count<history_capacity,"fixture archive room");
        for(auto i=rw.archive_count;i>0;--i)rw.archive[i]=rw.archive[i-1];
        rw.archive[0]=retiring;++rw.archive_count;
        const auto before=codec::encode(id,*resident,advanced->observation(),prior,6);
        const auto retired=codec::prepare_retirement(id,*resident,advanced->observation(),prior,index,6,1);
        check(retired==bytes,"retirement preserves exact integrated state and identity");
        check(codec::encode(id,*resident,advanced->observation(),prior,6)==before,"retirement preparation leaves source unchanged");
        auto altered=index;++altered.records.back().citizen.personality[0];
        bool rejected=false;
        try{(void)codec::prepare_retirement(id,*resident,advanced->observation(),prior,altered,6,1);}
        catch(const std::runtime_error&){rejected=true;}
        check(rejected,"altered retirement readback rejected");
        index.records.pop_back();
        check(!codec::decode(bytes,id,index).simulation,"missing archive prefix rejected");
        std::cout<<"PASS integrated external history replay and checkpoint binding above 512 identities\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
