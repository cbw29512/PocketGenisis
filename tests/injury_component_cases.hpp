#pragma once
#include "../storage/injury_episode_component.hpp"

namespace injury_component_cases {
template<class Check> inline void run(const Check& check){
    using namespace genesis::injury;
    namespace codec=genesis::storage::injury_component;
    using genesis::storage::Bytes;
    RecoveryRow row{};row.fill({20,500});
    WoundLedger<3> w{};unsigned hp=100;
    check(admit_wound(w,hp,42,90,100,resolve({Source::wildlife,hp,20,false,false}),200,row,0,1),"first codec wound");
    check(admit_wound(w,hp,42,91,101,resolve({Source::accident,hp,10,false,false}),400,row,0,1),"second codec wound");
    check(assess_wound(w,hp,42,90,120,999).result.valid&&hp==70,"persist failed wound");
    const auto bytes=codec::encode(w,7,42,120,hp);
    auto restored=codec::decode<3>(bytes,7,42,120,hp);
    check(codec::encode(restored,7,42,120,hp)==bytes&&restored.active[0].assessed_tick==120&&
          restored.active[0].assessment_roll==999,"canonical recovery bytes and actual outcome");
    check(!assess_wound(restored,hp,42,90,121,0).result.valid,"failed outcome survives decode");
    unsigned direct_hp=hp;
    const auto a=assess_wound(w,direct_hp,42,91,121,1);
    const auto b=assess_wound(restored,hp,42,91,121,1);
    check(a.result.success&&b.result.success&&direct_hp==hp&&hp==80&&
          codec::encode(w,7,42,121,hp)==codec::encode(restored,7,42,121,hp),"restart parity");
    auto rejects=[&](const Bytes& data,std::uint64_t seed,std::uint64_t pixel,
                     std::uint64_t tick,unsigned health){
        try{(void)codec::decode<3>(data,seed,pixel,tick,health);}
        catch(const std::runtime_error&){return true;}
        return false;
    };
    check(rejects(bytes,8,42,120,70)&&rejects(bytes,7,43,120,70)&&
          rejects(bytes,7,42,119,70)&&rejects(bytes,7,42,120,71),"reject incompatible world or health");
    auto broken=bytes;broken.pop_back();
    check(rejects(broken,7,42,120,70),"reject truncated component");
    broken=bytes;broken[codec::header_bytes]^=1;
    check(rejects(broken,7,42,120,70),"reject corrupt CRC");
    // Forge a valid checksum after changing the failed episode's last
    // raw roll to a success. Semantic validation must still refuse it.
    broken=bytes;
    const auto roll=codec::header_bytes+codec::episode_bytes-4;
    for(unsigned i=0;i<4;++i)broken[roll+i]=0;
    const auto crc=genesis::storage::crc32(broken,broken.size()-4);
    for(unsigned i=0;i<4;++i)broken[broken.size()-4+i]=std::uint8_t(crc>>(i*8));
    check(rejects(broken,7,42,120,70),"reject forged assessment despite valid checksum");
    // Forge duplicate active event IDs on different ticks while keeping
    // the row's chronology and checksum valid. Admission already forbids it.
    broken=bytes;
    const auto duplicate=codec::header_bytes+codec::episode_bytes+8;
    for(unsigned i=0;i<8;++i)broken[duplicate+i]=std::uint8_t(std::uint64_t{90}>>(i*8));
    const auto duplicate_crc=genesis::storage::crc32(broken,broken.size()-4);
    for(unsigned i=0;i<4;++i)broken[broken.size()-4+i]=std::uint8_t(duplicate_crc>>(i*8));
    check(rejects(broken,7,42,120,70),"duplicate active event rejected on decode");
    // A compact component encodes active entries only.
    const WoundLedger<3> empty{};
    const auto empty_bytes=codec::encode(empty,7,42,120,100);
    check(empty_bytes.size()==codec::header_bytes+4&&
          !codec::decode<3>(empty_bytes,7,42,120,100).count,"empty wound component");
}
}
