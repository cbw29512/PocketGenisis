#include "../storage/personality_evidence.hpp"
#include <iostream>
#include <stdexcept>
namespace d=genesis::personality_development;
namespace e=genesis::storage::personality_evidence;
namespace s=genesis::storage;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
template<class F> static void rejects(F f,const char* why){
    try{f();}catch(const std::runtime_error&){return;}
    throw std::runtime_error(why);
}
static void checksum(s::Bytes& b){
    const auto crc=s::crc32(b,b.size()-4);
    for(unsigned i=0;i<4;++i)b[b.size()-4+i]=static_cast<std::uint8_t>(crc>>(8*i));
}
int main(){
    try{
        s::world_identity::Uuid entropy{};entropy[0]=42;
        const e::Context context{s::world_identity::make(entropy,0,false),17,42};
        d::p::Traits traits{};traits.fill(50);
        d::State initial{645,traits,traits,0,0},actual=initial,reconstructed=initial;
        unsigned changed=0,unchanged=0;
        for(unsigned i=1;i<=200;++i){
            const d::Exposure event{645,i,43200ull*i,i,d::Experience::disaster_survival,
                100,true,d::Impact::civilization_shattering};
            const auto die=d::event_roll(context.seed,event.pixel_id,event.event_id);
            const auto record=d::advance(actual,event,die);
            check(record.valid,"actual candidate receipt");
            const auto bytes=e::encode(context,record);
            check(bytes.size()==e::size,"wire length");
            const auto decoded=e::decode(bytes,context);
            check(d::same_receipt(record,decoded)&&e::encode(context,decoded)==bytes,"exact receipt");
            check(d::replay(reconstructed,decoded,context.seed),"verified arithmetic replay");
            check(reconstructed.developed==actual.developed&&reconstructed.inherited==traits&&
                  reconstructed.last_tick==actual.last_tick&&reconstructed.last_sequence==i,
                  "history reconstructs actual state");
            check(!d::replay(reconstructed,decoded,context.seed),"duplicate sequence rejected");
            changed+=record.applied_delta!=0;unchanged+=record.applied_delta==0;
            if(i==1){
                auto corrupt=bytes;corrupt[20]^=1;
                rejects([&]{(void)e::decode(corrupt,context);},"invalid CRC");
                corrupt=bytes;corrupt[75]=100;checksum(corrupt);
                rejects([&]{(void)e::decode(corrupt,context);},"invalid die with valid CRC");
                auto foreign=context;++foreign.profile;
                rejects([&]{(void)e::decode(bytes,foreign);},"foreign profile");
                foreign=context;++foreign.seed;
                rejects([&]{(void)e::decode(bytes,foreign);},"foreign seed");
                foreign=context;foreign.world.uuid[0]^=1;
                rejects([&]{(void)e::decode(bytes,foreign);},"foreign world");
                auto forged=record;forged.roll=(die+1)%100;
                rejects([&]{(void)e::encode(context,forged);},"wrong event roll");
                auto wrong=initial;wrong.developed[0]=49;
                check(!d::replay(wrong,decoded,context.seed)&&wrong.last_sequence==0,
                      "different prior personality cannot be overwritten");
            }
        }
        check(changed&&unchanged,"changed and neutral evidence retained");
        std::cout<<"PASS personality evidence roundtrip and 200-event exact reconstruction\n";
        return 0;
    }catch(const std::exception& error){
        std::cerr<<"FAIL personality history evidence: "<<error.what()<<'\n';return 1;
    }
}
