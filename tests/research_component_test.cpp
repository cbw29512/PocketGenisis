#include "../storage/research_component.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
namespace a=annual_research;
namespace c=storage::research_component;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
template<class F> static void rejects(F f,const char* why){
    try{f();}catch(const std::exception&){return;}
    throw std::runtime_error(why);
}
static void checksum(storage::Bytes& bytes){
    const auto end=bytes.size()-4;const auto crc=storage::crc32(bytes,end);
    for(unsigned i=0;i<4;++i)bytes[end+i]=static_cast<std::uint8_t>(crc>>(i*8));
}
int main(){
    try{
        c::Context key{42,3,0,2,5};
        a::AnnualState state{},loaded{};
        const probability::ResearchInput paid{5000,0,1,true,true};
        check(a::resolve(state,1,5,paid,999).outcome==a::Outcome::failed,"real failure");
        check(a::resolve(state,2,5,paid,0).outcome==a::Outcome::advanced,"real advancement");
        const auto bytes=c::encode(state,key);
        c::decode(bytes,key,loaded);
        check(c::encode(loaded,key)==bytes,"exact record roundtrip");
        check(a::resolve(loaded,2,5,paid,0).outcome==a::Outcome::already_checked,
              "same-year roll blocked after restore");
        check(c::encode(loaded,key)==bytes,"duplicate roll changes no counters");
        auto foreign=key;++foreign.community;
        rejects([&]{c::decode(bytes,foreign,loaded);},"foreign community rejected");
        foreign=key;++foreign.technology;
        rejects([&]{c::decode(bytes,foreign,loaded);},"foreign technology rejected");
        foreign=key;++foreign.seed;
        rejects([&]{c::decode(bytes,foreign,loaded);},"foreign world rejected");
        foreign=key;--foreign.year;
        rejects([&]{c::decode(bytes,foreign,loaded);},"wrong year rejected");
        auto bad=bytes;bad.back()^=1;
        rejects([&]{c::decode(bad,key,loaded);},"CRC failure rejected");
        bad=bytes;bad[4]=99;checksum(bad);
        rejects([&]{c::decode(bad,key,loaded);},"unsupported format rejected");
        bad=bytes;bad[69]=2;checksum(bad);
        rejects([&]{c::decode(bad,key,loaded);},"invalid boolean rejected");
        bad=bytes;bad[70]^=1;checksum(bad);
        rejects([&]{c::decode(bad,key,loaded);},"fractional configured ppm rejected");
        check(c::encode(loaded,key)==bytes,"failed decode leaves destination unchanged");
        // Retained knowledge can be lost and later recovered. Lifetime
        // exposure counters and historical max must never be reset.
        state.level=0;loaded.level=0;++key.year;
        check(a::resolve(state,key.year,5,paid,0).outcome==a::Outcome::advanced&&
              a::resolve(loaded,key.year,5,paid,0).outcome==a::Outcome::advanced,
              "resume real research after loss");
        check(c::encode(state,key)==c::encode(loaded,key),"identical continued research");
        a::AnnualState taught{};taught.level=taught.historical_max=1;
        c::decode(c::encode(taught,key),key,loaded);
        check(loaded.level==1&&!loaded.attempts&&!loaded.checked,"taught knowledge without roll");
        auto malformed=state;malformed.effective_ppm=malformed.attempts*1000000;
        rejects([&]{(void)c::encode(malformed,key);},"impossible certain research exposure rejected");
        malformed=state;malformed.effective_ppm=0;
        rejects([&]{(void)c::encode(malformed,key);},"advances without winning faces rejected");
        // AI has its own 100-level ceiling and the existing native odds.
        c::Context ai{42,3,1,100,100};a::AnnualState final{};
        final.level=final.historical_max=99;
        check(a::resolve(final,100,100,paid,0).outcome==a::Outcome::advanced,"AI last level");
        c::decode(c::encode(final,ai),ai,loaded);
        check(loaded.level==100&&loaded.historical_max==100,"AI limit restored");
        std::cout<<"PASS annual research identity, exposure and resume component\n";
        return 0;
    }catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<'\n';return 1;}
}
