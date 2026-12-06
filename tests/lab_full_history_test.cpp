#include "../tools/lab_full_profile.hpp"
#include "../core/integrated_world.hpp"
#include "../storage/lab_full_history_index.hpp"
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <vector>

using namespace genesis;
namespace history=storage::lab_full_history;
static void check(bool ok,const char* why) {
    if(!ok)throw std::runtime_error(why);
}
template<class Fn> static void rejects(const Fn& fn,const char* why) {
    try{fn();}catch(const std::exception&){return;}
    throw std::runtime_error(why);
}
struct Directory {
    std::string path="/tmp/pg-full-history-XXXXXX";
    Directory(){if(!::mkdtemp(path.data()))throw std::runtime_error("mkdtemp failed");}
    ~Directory(){std::error_code error;std::filesystem::remove_all(path,error);}
};
static DeathRecord death(std::uint64_t id,std::uint64_t tick) {
    Citizen citizen{};
    citizen.id=id;citizen.parent1=1;citizen.parent2=2;citizen.birth_tick=1;
    citizen.health=0;citizen.thirst=100;
    return {citizen,tick,DeathCause::dehydration};
}
int main() {
    try {
        constexpr std::uint64_t seed=47,profile=0x123456789abcdef0ULL;
        history::Segment first{profile,seed,0,{death(5,100),death(3,200),death(4,200)}};
        check(history::valid_segment(first),"valid full-lab history rejected");
        static_assert(history::disk_row_size()==history::record_bytes+4);
        check(history::disk_row(first.records[0]).size()==history::disk_row_size(),
              "legacy disk row size differs from wire contract");
        const auto bytes=history::encode(first);
        const auto decoded=history::decode(bytes,profile);
        check(history::encode(decoded)==bytes,"full-lab history roundtrip changed bytes");
        rejects([&]{(void)history::decode(bytes,profile+1);},"foreign profile accepted");
        auto damaged=bytes;damaged.back()^=1;
        rejects([&]{(void)history::decode(damaged,profile);},"corrupt history CRC accepted");
        auto invalid=first;invalid.records[1].citizen.id=5;
        check(!history::valid_segment(invalid),"duplicate Pixel identity accepted");
        invalid=first;invalid.records[2].death_tick=50;
        check(!history::valid_segment(invalid),"out-of-order death accepted");

        Directory directory;
        auto index=history::DiskIndex::load(directory.path,seed,0,10,profile);
        history::publish_segment(directory.path,first);
        index.append(first);
        check(index.count()==3&&index.find(3)&&index.find(5),"external identity lookup failed");
        check(index.causes()[static_cast<unsigned>(DeathCause::dehydration)-1]==3,
              "cumulative death-cause count failed");
        std::vector<std::uint64_t> ids;
        check(index.visit([&](const DeathRecord& row){ids.push_back(row.citizen.id);return true;}),
              "history visitor failed");
        check(ids==std::vector<std::uint64_t>({3,4,5}),"history visitor is not ID ordered");

        index.extend(12);
        history::Segment second{profile,seed,3,{death(6,300)}};
        history::publish_segment(directory.path,second);
        index.append(second);
        check(index.count()==4&&index.fingerprint()!=0,"append did not update history identity");
        auto rebuilt=history::DiskIndex::load(directory.path,seed,4,12,profile);
        check(rebuilt.count()==4&&rebuilt.fingerprint()==index.fingerprint(),
              "disk history rebuild differs from appended index");
        check(rebuilt.find(6)&&!rebuilt.find(7),"disk index admitted an unknown identity");
        rejects([&]{(void)history::DiskIndex::load(directory.path,seed+1,4,12,profile);},
                "foreign world history accepted");
        rejects([&]{(void)history::DiskIndex::load(directory.path,seed,4,12,profile+1);},
                "foreign profile history accepted");
        auto conflict=second;conflict.records[0]=death(7,300);
        rejects([&]{history::publish_segment(directory.path,conflict);},
                "immutable history segment was overwritten");
        std::cout<<"PASS full-lab history segment, disk index, append and profile binding\n";
        return 0;
    }catch(const std::exception& error) {
        std::cerr<<"FAIL full-lab history: "<<error.what()<<'\n';
        return 1;
    }
}
