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
// Pre-surface checkpoints have a different terrain and water contract. They
// must not be silently resumed under physical maps and marine habitat rules.
static storage::Bytes prior_profile(storage::Bytes bytes){
    const auto version=static_cast<std::uint16_t>(c::version-1);
    bytes[4]=static_cast<std::uint8_t>(version);
    bytes[5]=static_cast<std::uint8_t>(version>>8);
    bytes[6]=2;bytes[7]=0;
    checksum(bytes);return bytes;
}
static storage::Bytes prior_profile_envelope(storage::Bytes bytes){
    constexpr unsigned payload=35;
    const auto version=static_cast<std::uint16_t>(c::version-1);
    bytes[payload+4]=static_cast<std::uint8_t>(version);
    bytes[payload+5]=static_cast<std::uint8_t>(version>>8);
    bytes[payload+6]=2;bytes[payload+7]=0;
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
        static_assert(c::version==2&&c::rules==6,"physical marine profile identity");
        auto sim=std::make_unique<integrated::Simulation>();
        check(sim->create(42),"create");
        w::Uuid entropy{};entropy[0]=1;const auto id=w::make(entropy,0,false);
        for(unsigned n=0;n<3600;++n)check(sim->step(60),"integrated care tick");

        const auto current=c::encode(*sim,1);
        auto current_decoded=c::decode(current);
        check(current_decoded.simulation&&current_decoded.source_rules==c::rules,
              "current physical-surface rules restore");

        const auto old=prior_profile(current);
        check(c::unsupported(old),"pre-surface profile requires migration");
        check(!c::decode(old).simulation,"pre-surface checkpoint cannot silently resume");

        Slots old_slots{};
        old_slots.data[0]=prior_profile_envelope(i::encode(id,*sim,1));
        const auto old_envelope=i::decode(old_slots.data[0]);
        check(!old_envelope.valid&&old_envelope.unsupported,
              "identified envelope marks pre-surface profile for migration");
        const auto old_load=i::load(old_slots,id);
        check(!old_load.checkpoint.state.simulation&&old_load.checkpoint.migration_required,
              "old identified save requires explicit migration");

        Slots slots{};
        slots.data[0]=i::encode(id,*sim,1);
        auto initial=i::load(slots,id);
        check(initial.checkpoint.state.simulation&&
              initial.checkpoint.state.source_rules==c::rules&&
              initial.checkpoint.state.generation==1&&w::equal(initial.identity,id),
              "current physical-profile world UUID recovery");

        for(unsigned n=0;n<100;++n)check(sim->step(60),"advance under current rules");
        auto saved=i::save(slots,id,*sim);
        check(saved.generation==2&&saved.slot==1,"alternate current-profile slot save");
        check(i::decode(slots.data[0]).valid,"previous current-profile slot retained");
        auto recovered=i::load(slots,id);
        check(recovered.checkpoint.state.simulation&&
              recovered.checkpoint.state.source_rules==c::rules&&
              recovered.checkpoint.state.generation==2&&w::equal(recovered.identity,id),
              "current-profile slot recovery");

        auto later=prior_profile(c::encode(*sim,3));
        check(!c::recover(c::encode(*sim,2),later).state.simulation,
              "reject higher-generation incompatible rules");
        auto future=current;future[6]=3;future[7]=0;checksum(future);
        check(c::unsupported(future),"unknown rules rejected");

        const auto official=w::make(entropy,123,true);
        check(!i::load(slots,official).checkpoint.state.simulation,
              "official world trial rejected");
        auto torn=slots.data[1];torn.pop_back();slots.data[1]=torn;
        auto fallback=i::load(slots,id);
        check(fallback.checkpoint.state.simulation&&
              fallback.checkpoint.state.source_rules==c::rules&&
              fallback.checkpoint.state.generation==1,
              "torn new save retains previous current-profile world");
        std::cout<<"PASS physical-surface checkpoint rejection, current rules, slot recovery and rollback refusal\n";
        return 0;
    }catch(const std::exception& e){
        std::cerr<<"FAIL physical-surface checkpoint compatibility: "<<e.what()<<'\n';
        return 1;
    }
}
