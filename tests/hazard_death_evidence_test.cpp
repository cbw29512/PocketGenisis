#include "../storage/hazard_death_evidence.hpp"
#include <iostream>
#include <stdexcept>

namespace h=genesis::hazard_death;
namespace i=genesis::injury;
namespace e=genesis::storage::hazard_death_evidence;
namespace s=genesis::storage;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
template<class F> static void rejects(F action,const char* why){
    bool rejected=false;
    try{action();}catch(const std::runtime_error&){rejected=true;}
    check(rejected,why);
}
int main(){
    try{
        s::world_identity::Uuid entropy{};entropy[0]=17;
        const e::Context context{s::world_identity::make(entropy,0,false),17,42};
        genesis::Citizen citizen{};citizen.id=645;citizen.birth_tick=100;
        citizen.health=40;citizen.x=7;citizen.y=8;
        const i::Source sources[]{i::Source::wildlife,i::Source::accident,
            i::Source::violence,i::Source::warfare,i::Source::disaster};
        for(unsigned n=0;n<5;++n){
            const auto hit=i::resolve({sources[n],40,100,false,false});
            h::Record record{};
            check(h::propose(citizen,19,400,hit,false,record),"valid lethal receipt");
            check(unsigned(record.cause)==7+n&&record.pixel_id==645&&
                  record.health_before==40&&record.damage==40&&!record.health_after,
                  "distinct cause and exact health receipt");
            const auto bytes=e::encode(context,record);
            check(bytes.size()==e::size,"fixed encoded width");
            const auto loaded=e::decode(bytes,context);
            check(e::encode(context,loaded)==bytes,"canonical roundtrip");
            check(loaded.event_id==19&&loaded.tick==400&&loaded.x==7&&loaded.y==8,
                  "event linkage and location");
            auto wrong=context;wrong.world.uuid[0]^=1;
            rejects([&]{e::decode(bytes,wrong);},"wrong world admitted");
            wrong=context;++wrong.profile;
            rejects([&]{e::decode(bytes,wrong);},"wrong profile admitted");
            wrong=context;++wrong.seed;
            rejects([&]{e::decode(bytes,wrong);},"wrong seed admitted");
            auto corrupt=bytes;corrupt[20]^=1;
            rejects([&]{e::decode(corrupt,context);},"corrupt record admitted");
            corrupt=bytes;corrupt.pop_back();
            rejects([&]{e::decode(corrupt,context);},"truncated record admitted");
            auto invalid=record;invalid.cause=static_cast<h::Cause>(6);
            rejects([&]{e::encode(context,invalid);},"legacy cause masquerades as hazard");
            invalid=record;invalid.health_after=1;
            rejects([&]{e::encode(context,invalid);},"living target recorded as fatal");
            invalid=record;invalid.damage=39;
            rejects([&]{e::encode(context,invalid);},"inconsistent damage");
            check(!h::propose(citizen,19,400,hit,true,record),"protected target");
            check(!record.event_id,"rejection must clear old receipt");
            check(!h::propose(citizen,0,400,hit,false,record),"missing event identity");
            check(!h::propose(citizen,19,99,hit,false,record),"before birth");
            auto wrong_citizen=citizen;wrong_citizen.id=1;
            check(!h::propose(wrong_citizen,19,400,hit,false,record),"founder fatality");
            wrong_citizen=citizen;wrong_citizen.health=39;
            check(!h::propose(wrong_citizen,19,400,hit,false,record),"stale receipt");
        }
        h::Record record{};
        const auto disease=i::resolve({i::Source::disease,40,100,false,false});
        check(!h::propose(citizen,19,400,disease,false,record),"existing disease cause");
        const auto nonfatal=i::resolve({i::Source::wildlife,40,10,false,false});
        check(!h::propose(citizen,19,400,nonfatal,false,record),"nonfatal receipt");
        std::cout<<"PASS distinct hazard fatality codes, evidence admission and world-bound codec\n";
        return 0;
    }catch(const std::exception& error){
        std::cerr<<"FAIL hazard fatality evidence: "<<error.what()<<'\n';return 1;
    }
}
