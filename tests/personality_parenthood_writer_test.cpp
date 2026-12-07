#define PG_LAB_PERSONALITY_DEVELOPMENT_EXPERIMENT
#define PG_LAB_PERSONALITY_PARENTHOOD_EXPERIMENT
#include "../tools/lab_full_profile.hpp"
#include "../core/integrated_profile.hpp"
#include "../core/lifecycle.hpp"
#include "../tools/lab_personality_parenthood_evidence.hpp"
#include "../storage/lab_world_component.hpp"
#include <iostream>
#include <sstream>
#include <cstdlib>
#include <iterator>

using namespace genesis;
namespace d=personality_development;
namespace p=d::parenthood;
namespace b=storage::lab_biology;
namespace fs=std::filesystem;
using Writer=lab::ParenthoodPersonalityEvidence;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
template<class F> static void rejects(F f,const char* why){
    try{f();}catch(const std::runtime_error&){return;}
    throw std::runtime_error(why);
}
struct Directory{
    std::string path="/tmp/pg-personality-writer-XXXXXX";
    Directory(){if(!::mkdtemp(path.data()))throw std::runtime_error("mkdtemp failed");}
    ~Directory(){std::error_code error;fs::remove_all(path,error);}
};
static std::string read(const std::string& prefix){
    std::ifstream in(prefix+".personality-events.csv");
    if(!in)throw std::runtime_error("missing experience evidence");
    return {std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>()};
}
static void safe_roll(Rng& stream){
    for(std::uint64_t seed=1;seed<10000;++seed){
        Rng trial{seed};std::uint32_t roll{};
        if(trial.bounded(10000,roll)&&roll>=1500){stream.state=seed;return;}
    }
    throw std::runtime_error("no safe birth fixture");
}
static std::string row(const d::Receipt& r){
    const auto& e=r.source;
    std::ostringstream out;
    out<<e.tick<<','<<e.pixel_id<<','<<e.event_id<<','<<(e.event_id&~p::source_tag)
        <<','<<e.sequence<<','<<d::version<<','<<unsigned(e.experience)<<','
        <<unsigned(e.impact)<<','<<e.significance<<','<<r.roll<<','<<unsigned(r.trait)
        <<','<<r.requested_delta<<','<<r.applied_delta;
    for(auto t:r.before)out<<','<<unsigned(t);
    for(auto t:r.after)out<<','<<unsigned(t);
    out<<'\n';return out.str();
}
static std::string deliver_checked(World& w){
    safe_roll(w.streams[health_events]);safe_roll(w.streams[parental_health_events]);
    ++w.tick;const auto event=p::source_tag|w.next_citizen_id;
    std::string expected;
    for(unsigned i=0;i<2;++i){
        const auto& parent=w.descendants[i];
        const d::Exposure exposure{parent.id,event,w.tick,parent.personality_sequence+1,
            d::Experience::parenthood,p::significance,true,d::Impact::personal};
        const auto receipt=d::resolve(d::project(parent),exposure,d::event_roll(w.seed,parent.id,event));
        check(receipt.valid,"invalid expected experience");expected+=row(receipt);
    }
    deliver(w,w.descendants[0],w.descendants[1]);
    check(!p::failed,"delivery evidence failure");
    return expected;
}
int main(){
    try{
        Directory temp;const auto first=temp.path+"/first",second=temp.path+"/second";
        auto owner=std::make_unique<World>();auto& w=*owner;initialize(w,42);
        w.tick=1;deliver(w,w.founders[0],w.founders[1],true);
        w.tick=2;deliver(w,w.founders[0],w.founders[1],true);
        w.tick=25*ticks_per_year;
        for(unsigned i=0;i<2;++i){
            auto& c=w.descendants[i];c.purpose=Purpose::gatherer;
            c.health=100;c.hunger=c.thirst=0;
        }
        std::string previous,header;
        {
            Writer evidence(first);header=read(first);
            const auto first_birth=w.next_citizen_id;
            const auto expected=deliver_checked(w);
            evidence.reconcile(w,first_birth);evidence.flush();previous=read(first);
            check(previous==header+expected,"actual writer records both parents exactly");
            rejects([&]{Writer duplicate(first);},"duplicate writer accepted");
            check(read(first)==previous,"duplicate writer truncated history");
        }
        rejects([&]{Writer duplicate(first);},"existing evidence overwritten");
        check(read(first)==previous,"closed segment history overwritten");
        auto restored=b::decode(b::encode(w),w.seed,w.tick);
        {
            Writer evidence(second);const auto first_birth=restored->next_citizen_id;
            const auto expected=deliver_checked(*restored);
            evidence.reconcile(*restored,first_birth);evidence.flush();
            check(read(second)==header+expected,"restart evidence exact and not duplicated");
            check(!lab::parenthood_audit::complete(*restored,first_birth,nullptr,0),
                  "missing receipt batch detected after actual birth");
            check(lab::parenthood_audit::complete(*restored,restored->next_citizen_id,nullptr,0),
                  "no-birth tick requires no receipts");
            const auto& child=restored->descendants[restored->descendant_count-1];
            const auto old=restored->descendants[0].personality;
            p::delivery(*restored,child,restored->descendants[0],restored->descendants[1]);
            check(p::failed&&restored->descendants[0].personality==old&&
                  restored->descendants[0].personality_sequence==2,"duplicate delivery rejected");
            rejects([&]{evidence.flush();},"failed segment permitted to flush");
            check(read(second)==header+expected,"duplicate receipt reached file");
        }
        check(read(first)==previous,"prior segment altered");
        std::cout<<"PASS personality writer, exact rows, restart and duplicate rejection\n";return 0;
    }catch(const std::exception& error){
        std::cerr<<"FAIL personality writer: "<<error.what()<<'\n';return 1;
    }
}
