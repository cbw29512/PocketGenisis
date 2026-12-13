#define PG_LAB_MVP_WIRING_EXPERIMENT
#define PG_CONFLICT_GATE_FACES 500
#define PG_CONFLICT_ESCALATION_FACES 500
#define PG_CONFLICT_MAX_DAMAGE 100
#include "../tools/lab_full_profile.hpp"
#include "../storage/lab_full_checkpoint.hpp"
#include "../tools/lab_recovery_evidence.hpp"
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace rt=injury::runtime;
namespace fs=std::filesystem;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(int argc,char** argv){
    try {
        check(argc==2,"requires empty evidence directory");
        const fs::path root=argv[1];check(fs::is_directory(root)&&fs::is_empty(root),"empty fixture");
        fs::create_directory(root/"a");fs::create_directory(root/"b");
        auto s=std::make_unique<integrated::State>();auto& w=s->world;auto& k=s->knowledge;
        w.seed=47;w.tick=20*ticks_per_year;w.descendant_count=2;w.next_citizen_id=5;
        for(unsigned i=0;i<2;++i){
            auto& c=w.descendants[i];c=Citizen{};c.id=3+i;c.birth_tick=1;c.x=10;c.y=10;
            c.health=100;c.personality.fill(50);c.birth_personality=c.personality;
        }
        auto& worker=w.descendants[0];auto& patient=w.descendants[1];
        auto* holder=discovery::insert_holder(k,worker.id);check(holder!=nullptr,"real holder");
        holder->community=0;holder->known=discovery::tech_bit(discovery::wound_care);
        k.community_count=1;k.communities[0].id=1;k.next_community=2;
        auto* known=discovery::reserve_annual(k,0,discovery::wound_care);
        check(known!=nullptr,"actual retained level");known->level=known->historical_max=5;
        w.tiles[construction::location(worker)].wood=2;
        const auto hit=injury::resolve({injury::Source::accident,100,30,false,false});
        std::uint64_t event=1;
        for(;event<10000;++event){
            const auto e=injury::admit_episode(4,event,w.tick,hit,700,rt::natural_row,0,rt::rule);
            auto aided=e;aided.rule=rt::first_aid_rule;
            if(injury::assessment_face(w.seed,e)>=e.winning_faces&&
               injury::assessment_face(w.seed,aided)<350)break;
        }
        check(event<10000,"controlled deterministic natural fail and aided success");
        std::uint64_t split=0;
        {
            lab::RecoveryEvidence evidence((root/"a"/"seed-47").string());
            check(rt::Admit{s->wounds}(w,patient,event,hit,700),"actual nonfatal injury admission");
            patient.health=static_cast<std::uint8_t>(hit.health_after);
            w.tick=s->wounds.patients.front().active.front().due;split=w.tick;
            check(rt::finish(s->wounds,w)&&patient.permanent_wound_points==30&&patient.health==70,
                  "actual natural assessment fails");
            evidence.flush();
        }
        auto bytes=storage::injury_registry::encode(s->wounds,w);
        s->wounds=storage::injury_registry::decode(bytes,w);
        {
            lab::RecoveryEvidence evidence((root/"b"/"seed-47").string());
            {work_accident::Capture work;
            check(injury::medical::treat(s->wounds,w,k,worker,nullptr)&&
                  w.tiles[construction::location(worker)].wood==1&&
                  worker.career_time.ticks[career::work_time::index(9)]==1&&
                  patient.health==70&&patient.permanent_wound_points==0&&
                  work.pending().work.size()==1,"actual paid treatment only");}
            ++w.tick;
            const auto paid=s->wounds.patients.front().active.front();
            check(paid.care_level==5&&paid.winning_faces==350,"actual level-five D1000 threshold");
            bytes=storage::injury_registry::encode(s->wounds,w);
            s->wounds=storage::injury_registry::decode(bytes,w);
            check(storage::injury_registry::encode(s->wounds,w)==bytes,"pending treatment exact checkpoint");
            known->level=0;w.tick=paid.due;
            check(rt::finish(s->wounds,w)&&patient.health==100&&rt::valid(s->wounds,w),
                  "actual paid recovery remains unchanged after knowledge loss");
            evidence.flush();
        }
        std::ofstream bounds(root/"bounds.txt");bounds<<split<<' '<<w.tick<<'\n';bounds.close();
        check(bool(bounds),"fixture bounds");
        std::cout<<"PASS actual paid wound level, writer, checkpoint and assessment\n";
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
