#define PG_INFANT_CARE_PROBE
#include "../storage/identified_slots.hpp"
#include <iostream>
using namespace genesis;
namespace c=storage::integrated_checkpoint;
namespace i=storage::identified_checkpoint;
namespace w=storage::world_identity;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
static void checksum(storage::Bytes& bytes){
    const auto crc=storage::crc32(bytes,bytes.size()-4);
    for(unsigned n=0;n<4;++n)bytes[bytes.size()-4+n]=static_cast<std::uint8_t>(crc>>(8*n));
}
// Fixture reheaders the unchanged payload layout to legacy rules. It is
// not a captured physical SD save; a real legacy producer check follows.
static storage::Bytes legacy(storage::Bytes bytes){
    bytes[6]=1;bytes[7]=0;checksum(bytes);return bytes;
}
static storage::Bytes legacy_envelope(storage::Bytes bytes){
    constexpr unsigned payload=35;
    bytes[payload+6]=1;bytes[payload+7]=0;
    storage::Bytes inner(bytes.begin()+payload,bytes.end()-4);
    checksum(inner);
    std::copy(inner.begin(),inner.end(),bytes.begin()+payload);
    checksum(bytes);return bytes;
}
struct Slots{
    storage::Bytes data[2];
    i::SlotRead read(int slot){return {data[slot],data[slot].empty()};}
    void publish(int slot,const storage::Bytes& bytes){data[slot]=bytes;}
};
int main(){
    try{
        static_assert(c::rules==2,"opt-in profile");
        auto sim=std::make_unique<integrated::Simulation>();
        check(sim->create(42),"create");
        w::Uuid entropy{};entropy[0]=1;const auto id=w::make(entropy,0,false);
        for(unsigned n=0;n<3600;++n)check(sim->step(60),"integrated care tick");
        const auto current=c::encode(*sim,1);
        const auto old=legacy(current);
        auto restored=c::decode(old);
        check(restored.simulation&&restored.source_rules==1,"read legacy layout");
        check(c::encode(*restored.simulation,1)==current,"all state unchanged across upgrade");
        Slots slots{};slots.data[0]=legacy_envelope(i::encode(id,*sim,1));
        auto initial=i::load(slots,id);
        check(initial.checkpoint.state.simulation&&initial.checkpoint.state.source_rules==1,"legacy world UUID recovery");
        for(unsigned n=0;n<100;++n)check(restored.simulation->step(60),"advance under new rules");
        auto saved=i::save(slots,id,*restored.simulation);
        check(saved.generation==2&&saved.slot==1,"alternate slot migration");
        check(i::decode(slots.data[0]).valid,"legacy slot retained");
        auto mixed=i::load(slots,id);
        check(mixed.checkpoint.state.simulation&&mixed.checkpoint.state.source_rules==2&&
              mixed.checkpoint.state.generation==2&&w::equal(mixed.identity,id),"mixed rules recovery");
        auto later=legacy(c::encode(*restored.simulation,3));
        check(!c::recover(c::encode(*restored.simulation,2),later).state.simulation,"reject rules downgrade");
        auto future=current;future[6]=3;checksum(future);
        check(c::unsupported(future),"unknown rules rejected");
        const auto official=w::make(entropy,123,true);
        check(!i::load(slots,official).checkpoint.state.simulation,"official world trial rejected");
        auto torn=slots.data[1];torn.pop_back();slots.data[1]=torn;
        auto fallback=i::load(slots,id);
        check(fallback.checkpoint.state.simulation&&fallback.checkpoint.state.source_rules==1,"torn new save retains old world");
        std::cout<<"PASS care rules migration, integrated ticks, mixed slots, rollback refusal and recovery\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
