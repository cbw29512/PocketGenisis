#define PG_LAB_GENESIS_ORIGIN_EXPERIMENT
#include "../tools/lab_full_statistics.hpp"
#include "../core/genesis_cohort_transaction.hpp"
#include "../storage/lab_world_component.hpp"
#include "../storage/lab_full_history_index.hpp"
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace g=genesis_cohort;
namespace b=storage::lab_biology;
static void check(bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);}
struct Scratch {
    std::string path="/tmp/pg-genesis-origin-XXXXXX";
    Scratch(){if(!::mkdtemp(path.data()))throw std::runtime_error("mkdtemp failed");}
    ~Scratch(){std::error_code error;std::filesystem::remove_all(path,error);}
};
int main(){
    try{
        static_assert(b::version==4);
        auto world=std::make_unique<World>();auto& w=*world;
        initialize(w,42);
        founder_policy::Sanctuary eden{0,0,1,1,founder_policy::Phase::founding};
        for(auto& f:w.founders){f.x=0;f.y=0;}
        const auto cohort=g::propose(w,eden);
        check(cohort.status==g::Status::ready,"origin fixture proposal");
        const auto before=b::encode(w);
        unsigned receipts=0;
        const auto accept=[&](const g::Proposal& batch) noexcept {
            if(batch.generation_id!=3||batch.arrivals.size()!=20)return false;
            ++receipts;return true;
        };
        const auto reject=[](const g::Proposal&) noexcept {return false;};
        const auto invalid_history=[](const World&) noexcept {return false;};
        check(g::commit(w,eden,invalid_history,accept).status==g::CommitStatus::invalid_history&&
              !receipts&&b::encode(w)==before,"invalid pre-state mutated world or evidence");
        check(g::commit(w,eden,valid_population,reject).status==g::CommitStatus::evidence_refused&&
              b::encode(w)==before,"refused evidence mutated world");
        const auto initial=g::commit(w,eden,valid_population,accept);
        check(initial.status==g::CommitStatus::committed&&initial.generation_id==3&&receipts==1&&
              w.descendant_count==20&&w.next_citizen_id==23,"initial transaction incomplete");
        const auto initial_bytes=b::encode(w);
        check(g::commit(w,eden,valid_population,accept).admission_status==g::Status::mortal_survives&&
              receipts==1&&b::encode(w)==initial_bytes,"duplicate initial cohort admitted");
        for(unsigned i=0;i<g::size;++i){
            const auto& c=w.descendants[i];
            check(founder_created(c)&&valid_origin(c)&&valid_arrival(c,0)&&
                biological_age_years(c,0)==18&&life_stage(c,0)==LifeStage::adult,
                "created adult origin and age");
            check(biological_age_years(c,37*ticks_per_year)==55&&
                life_stage(c,37*ticks_per_year)==LifeStage::elder,"age offset through elder boundary");
        }
        check(valid_population(w),"created adults rejected by population validation");
        const auto bytes=b::encode(w);
        auto restored=b::decode(bytes,w.seed,w.tick);
        check(b::encode(*restored)==bytes&&restored->descendants[0].genesis_generation_id==3&&
              restored->descendants[0].initial_age_years==18,"origin schema roundtrip");
        // Reject coherent-looking but incomplete/mislabeled cohorts.
        --restored->descendant_count;--restored->next_citizen_id;
        check(!valid_population(*restored),"partial creation cohort accepted");
        restored=b::decode(bytes,w.seed,w.tick);
        restored->descendants[19].genesis_generation_id=4;
        check(!valid_population(*restored),"misassigned cohort member accepted");
        restored=b::decode(bytes,w.seed,w.tick);
        restored->tick=1;restored->descendants[19].birth_tick=1;
        check(!valid_population(*restored),"mixed creation ticks accepted");
        auto archived=w.descendants[0];archived.health=0;archived.thirst=100;
        namespace history=storage::lab_full_history;
        history::Segment segment{123,w.seed,0,{{archived,1,DeathCause::dehydration}}};
        static_assert(history::disk_row_size()==history::record_bytes+4);
        check(history::disk_row(segment.records[0]).size()==history::disk_row_size(),
              "Genesis disk row size differs from wire contract");
        const auto history_bytes=history::encode(segment);
        const auto decoded=history::decode(history_bytes,123);
        check(history::encode(decoded)==history_bytes&&
              decoded.records[0].citizen.genesis_generation_id==3&&
              decoded.records[0].citizen.birth_tick==0,"tick-zero origin lost in archive");
        // Retirement: the cohort anchor now exists only on disk.
        Scratch scratch;
        auto index=history::DiskIndex::load(scratch.path,w.seed,0,23,123);
        history::publish_segment(scratch.path,segment);
        index.append(segment);
        auto external=b::decode(bytes,w.seed,w.tick);
        external->tick=1;
        for(unsigned i=1;i<g::size;++i)
            external->descendants[i-1]=external->descendants[i];
        external->descendants[--external->descendant_count]=Citizen{};
        GenesisChronology chronology{};
        check(storage::valid_history_view(*external,index,&chronology)&&chronology.generations==1&&
              chronology.last_id==3&&chronology.last_tick==0,"split live/archive cohort rejected");
        const auto external_bytes=b::encode_external(*external,index);
        auto external_restored=b::decode_external(external_bytes,w.seed,1,index);
        check(storage::valid_history_view(*external_restored,index)&&
              b::encode_external(*external_restored,index)==external_bytes,
              "external cohort checkpoint roundtrip");
        external_restored->descendants[18].birth_tick=1;
        check(!storage::valid_history_view(*external_restored,index),"retired anchor mismatch accepted");
        bool bad_external=false;
        try{(void)b::encode_external(*external_restored,index);}catch(const std::exception&){bad_external=true;}
        check(bad_external,"invalid external chronology could be checkpointed");
        // A later branch is legal only after the last earlier mortal dies.
        auto recovered=b::decode(bytes,w.seed,w.tick);
        recovered->tick=1;
        for(unsigned i=0;i<g::size;++i){
            auto c=recovered->descendants[i];c.health=0;c.thirst=100;
            recovered->archive[recovered->archive_count++]={c,1,DeathCause::dehydration};
            recovered->descendants[i]=Citizen{};
        }
        recovered->descendant_count=0;
        const auto second=g::propose(*recovered,eden);
        check(second.status==g::Status::ready&&second.generation_id==23,"second branch proposal");
        const auto extinct=b::encode(*recovered);
        check(g::commit(*recovered,eden,valid_population,reject).status==g::CommitStatus::evidence_refused&&
              b::encode(*recovered)==extinct,"failed recovery changed archive");
        unsigned recovery_receipts=0;
        const auto recovery_sink=[&](const g::Proposal& batch) noexcept {
            if(batch.reason!=g::Reason::extinction_recovery||batch.generation_id!=23||
               batch.creation_tick!=1)return false;
            ++recovery_receipts;return true;
        };
        const auto recovery=g::commit(*recovered,eden,valid_population,recovery_sink);
        check(recovery.status==g::CommitStatus::committed&&recovery_receipts==1&&
              recovered->next_citizen_id==43&&recovered->archive_count==20,
              "extinction transaction lost history or identities");
        const auto recovery_bytes=b::encode(*recovered);
        auto resumed=b::decode(recovery_bytes,w.seed,1);
        check(g::commit(*resumed,eden,valid_population,recovery_sink).admission_status==g::Status::mortal_survives&&
              recovery_receipts==1&&b::encode(*resumed)==recovery_bytes,
              "restore repeated recovery");
        check(valid_population(*recovered),"valid extinction recovery genealogy rejected");
        recovered->tick=2;recovered->archive[19].death_tick=2;
        check(!valid_population(*recovered),"second Genesis before extinction accepted");
        auto wrong=bytes;wrong[4]=3; // legacy schema, recompute CRC
        const auto crc=storage::crc32(wrong,wrong.size()-4);
        for(unsigned i=0;i<4;++i)wrong[wrong.size()-4+i]=static_cast<std::uint8_t>(crc>>(8*i));
        bool rejected=false;
        try{(void)b::decode(wrong,w.seed,w.tick);}catch(const std::exception&){rejected=true;}
        check(rejected,"legacy schema accepted despite valid CRC");
        Citizen child{};child.id=23;child.parent1=3;child.parent2=4;child.birth_tick=gestation_ticks;
        const auto lookup=[&](std::uint64_t id){return PersonRecord{live_citizen(w,id),false,0};};
        check(valid_genealogy(child,child.birth_tick,24,lookup),"created adults cannot be biological parents");
        check(!founder_created(child)&&biological_age_years(child,child.birth_tick)==0,
              "ordinary child incorrectly receives creation age");
        auto invalid=w.descendants[0];invalid.initial_age_years=17;
        check(!valid_origin(invalid),"invalid creation age accepted");
        invalid=w.descendants[0];invalid.parent1=3;
        check(!valid_origin(invalid),"incorrect founder genealogy accepted");
        invalid=w.descendants[0];invalid.genesis_generation_id=0;
        check(!valid_origin(invalid)&&!valid_arrival(invalid,0),"fake biological tick-zero birth accepted");
        std::cout<<"PASS created origin, biological age, genealogy and codec roundtrip\n";return 0;
    }catch(const std::exception& e){
        std::cerr<<"FAIL Genesis origin: "<<e.what()<<'\n';return 1;
    }
}
