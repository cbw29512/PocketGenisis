#pragma once
#include "../storage/lab_ecology_component.hpp"
#include <iostream>
#include <stdexcept>

namespace genesis::lab::ecology_checks {
namespace c=storage::lab_ecology;
inline void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
template<class F> inline void rejects(F f,const char* why){
    try{f();}catch(const std::exception&){return;}
    throw std::runtime_error(why);
}
inline c::Context context(const integrated::State& s){
    return {s.world.seed,s.world.tick,livestock::captures(s.animals),s.animals.meat_produced};
}
inline void checksum(storage::Bytes& bytes){
    const auto end=bytes.size()-4;const auto crc=storage::crc32(bytes,end);
    for(unsigned i=0;i<4;++i)bytes[end+i]=static_cast<std::uint8_t>(crc>>(8*i));
}
inline void qualify(integrated::Simulation& origin){
    const auto key=context(origin.state());
    const auto bytes=c::encode(origin.state(),key);
    auto loaded=c::decode(bytes,key);
    check(c::encode(*loaded,key)==bytes,"ecology exact byte roundtrip");
    auto wrong=key;++wrong.seed;
    rejects([&]{(void)c::decode(bytes,wrong);},"foreign ecology seed rejected");
    wrong=key;++wrong.tick;
    rejects([&]{(void)c::decode(bytes,wrong);},"wrong ecology tick rejected");
    wrong=key;++wrong.captures;
    rejects([&]{(void)c::decode(bytes,wrong);},"foreign livestock ledger rejected");
    auto bad=bytes;bad.back()^=1;
    rejects([&]{(void)c::decode(bad,key);},"ecology CRC rejected");
    bad=bytes;bad[4]=99;checksum(bad);
    rejects([&]{(void)c::decode(bad,key);},"unknown ecology schema rejected");
    bad=bytes;bad[46+2]=255;checksum(bad);
    rejects([&]{(void)c::decode(bad,key);},"invalid biome rejected despite corrected CRC");
    ++loaded->ecology.deaths;
    rejects([&]{(void)c::encode(*loaded,key);},"broken wildlife balance rejected");
    --loaded->ecology.deaths;
    // All other components are copied in memory; this is not a full
    // disk checkpoint. Only the ecology maps are reconstructed from bytes.
    auto state=std::make_unique<integrated::State>(origin.state());
    c::install(*state,*loaded);
    auto twin=std::make_unique<integrated::Simulation>();
    check(twin->restore(*state,origin.observation()),"decoded ecology integrates with actual world");
    state.reset();loaded.reset();
    const auto begin=origin.state().world.tick;
    for(unsigned i=0;i<3600;++i){
        check(world_step::step(origin,lab::full_engine::default_cadence)&&
              world_step::step(*twin,lab::full_engine::default_cadence),
              "actual ecology replay tick");
    }
    const auto& a=origin.state();const auto& b=twin->state();
    check(a.world.tick==begin+3600&&b.world.tick==a.world.tick,"actual clock continued");
    check(c::encode(a,context(a))==c::encode(b,context(b)),
          "exact ecology bytes after real breeding and migration pulses");
    for(std::size_t i=0;i<a.world.tiles.size();++i){
        const auto& x=a.world.tiles[i];const auto& y=b.world.tiles[i];
        check(x.food==y.food&&x.water==y.water&&x.wood==y.wood&&x.stone==y.stone,
              "same physical resource transactions");
    }
    for(unsigned i=0;i<stream_count;++i)
        check(a.world.streams[i].state==b.world.streams[i].state,"same gameplay RNG");
    check(integrated::valid(a)&&integrated::valid(b),"integrated ecology boundaries valid");
    std::cout<<"PASS full-lab ecology component roundtrip and 3600 replay ticks bytes="
             <<bytes.size()<<'\n';
}
}
