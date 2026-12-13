#define PG_LAB_MVP_WIRING_EXPERIMENT
#define PG_CONFLICT_GATE_FACES 500
#define PG_CONFLICT_ESCALATION_FACES 500
#define PG_CONFLICT_MAX_DAMAGE 100
#include "../tools/lab_full_profile.hpp"
#include "../storage/lab_full_checkpoint.hpp"
#include "../tools/lab_research_evidence.hpp"
#include "../storage/lab_full_history_segment.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>
using namespace genesis;
namespace d=discovery;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
static void add(World& w,unsigned slot,unsigned x=10){
    auto& c=w.descendants[slot];c=Citizen{};c.id=slot+3;c.birth_tick=1;c.parent1=1;c.parent2=2;c.genesis_generation_id=3;c.initial_age_years=18;c.x=x;c.y=10;
    c.health=100;c.personality.fill(50);c.birth_personality=c.personality;
    w.descendant_count=slot+1;w.next_citizen_id=slot+4;
}
struct Evidence {
    std::vector<d::ResearchReceipt> rows;
    static void capture(void* ctx,const d::ResearchReceipt& r) noexcept{
        static_cast<Evidence*>(ctx)->rows.push_back(r);
    }
    Evidence(){d::research_sink=capture;d::research_context=this;}
    ~Evidence(){d::research_sink=nullptr;d::research_context=nullptr;}
};
static std::unique_ptr<integrated::State> fixture(unsigned level){
    auto s=std::make_unique<integrated::State>();auto& w=s->world;
    initialize(w,47);w.tick=20*ticks_per_year;add(w,0);
    for(auto& t:w.tiles)t.food=t.wood=t.stone=0;
    auto* holder=d::insert_holder(s->knowledge,3);check(holder!=nullptr,"actual holder");holder->community=0;
    s->knowledge.community_count=1;s->knowledge.communities[0].id=1;s->knowledge.next_community=2;
    if(level){
        for(auto tech:{d::fire,d::oral_teaching}){
            holder->known=holder->known|d::tech_bit(tech);
            auto* a=d::reserve_annual(s->knowledge,0,tech);check(a!=nullptr,"actual retained level");
            a->level=a->historical_max=tech==d::oral_teaching?level:1;
        }
    }
    s->knowledge.last_teaching=w.tick-60;s->knowledge.last_opportunity=w.tick;
    return s;
}
int main(int argc,char** argv){
    try{
        Evidence evidence;
        // The newly appended research ID is an actual affordable primitive
        // topic. A selected controlled stream exercises a real success,
        // not a claim about long-horizon frequency.
        {
            auto s=fixture(0);auto& w=s->world;auto& k=s->knowledge;auto& actor=w.descendants[0];
            auto& stock=w.tiles[construction::location(actor)];stock.food=1;
            k.last_opportunity=w.tick-d::normal_cadence+1;
            std::uint64_t stream=0;std::uint32_t die=0;
            for(;;++stream){Rng r{stream};r.bounded(1000,die);if(die==0)break;}
            w.streams[research].state=stream;
            const auto options=d::research_options(w,k,actor,w.tick+1);
            check(options.count>=1&&options.topics[d::oral_teaching].available,"actual new technology research offer");
            for(w.seed=1;d::select_topic(options,w,actor,w.tick+1)!=d::oral_teaching;++w.seed){}
            ++w.tick;
            {project_labor::Scope projects;
            check(d::advance(w,k).kind==d::EventKind::started&&stock.food==0&&k.experiment_count==1,
                  "actual oral instruction experiment pays food");}
            for(unsigned i=0;i<d::work_required;++i){
                ++w.tick;actor.action=Action::idle;
                project_labor::Scope projects;work_accident::Capture work;
                (void)d::advance(w,k);
                check(work.pending().work.size()==1&&work.pending().work[0].role==3,"actual paid research step");
            }
            check(k.first[d::oral_teaching].founder==actor.id&&k.successes==1&&
                  d::actor_knows(k,actor,d::oral_teaching)&&evidence.rows.back().drawn&&
                  evidence.rows.back().roll==0,"actual D1000 discovery unlocks retained oral instruction");
        }
        bool chose_research=false,chose_teaching=false;
        for(unsigned seed=1;seed<=40&&!(chose_research&&chose_teaching);++seed){
            auto s=fixture(3);auto& w=s->world;auto& k=s->knowledge;auto& teacher=w.descendants[0];
            w.seed=seed;add(w,1);w.tiles[construction::location(teacher)].food=1;
            k.last_opportunity=w.tick-d::normal_cadence+1;
            check(d::new_research_pressure(w,k,teacher,d::normal_cadence,nullptr)==career::scale&&
                  d::new_teaching_pressure(w,k,teacher,nullptr)==career::scale,
                  "both actual research and teaching are possible");
            std::array<career::LocalWorkOffer,11> offers{};
            offers[8]={career::scale,50,100,true};offers[10]={career::scale,50,100,true};
            const auto choice=career::choose_local_work(offers,w.seed,teacher.id,w.tick+1,UINT64_C(0x464f4f4443415245));
            livestock::Work policy{{k,s->sites,s->reserve,s->farms,s->home,d::normal_cadence},s->wild,s->animals};
            check(policy(w,teacher)&&policy.knowledge_count==1&&policy.teaching_choices[0]==(choice==10),
                  "actual D100 selects competing knowledge work");
            ++w.tick;project_labor::Scope projects;policy.apply_knowledge_choices(w,projects);
            work_accident::Capture work;
            const auto event=d::advance(w,k);
            if(choice==8){
                check(event.kind==d::EventKind::started&&k.experiment_count==1&&
                      !k.teachings&&!teacher.career_time.last_tick&&work.pending().work.empty(),
                      "research intent cannot be silently replaced with teaching");
                chose_research=true;
            }else{
                check(choice==10&&event.kind==d::EventKind::taught&&k.teachings==1&&
                      !k.experiment_count&&teacher.career_time.ticks[career::work_time::index(13)]==1&&
                      work.pending().work.size()==1&&w.tiles[construction::location(teacher)].food==1,
                      "teaching intent cannot spend research supplies");
                chose_teaching=true;
            }
        }
        check(chose_research&&chose_teaching,"both competing knowledge roles selected");
        for(unsigned level=1;level<=5;++level){
            auto s=fixture(level);auto& w=s->world;auto& k=s->knowledge;auto& teacher=w.descendants[0];
            unsigned credit=0,saved=0;
            for(unsigned i=0;i<5;++i){
                if(i){w.descendants[i].x=30;w.tick=k.last_teaching+k.teaching_interval-1;}
                add(w,i+1);
                auto& learner=w.descendants[i+1];
                teacher.action=learner.action=Action::idle;teacher.hunger=teacher.thirst=0;
                k.last_opportunity=w.tick;
                check(d::new_teaching_pressure(w,k,teacher,nullptr)==career::scale,
                      "real eligible untrained local learner presents teaching demand");
                livestock::Work policy{{k,s->sites,s->reserve,s->farms,s->home,d::normal_cadence},s->wild,s->animals};
                check(policy(w,teacher)&&policy.knowledge_count==1&&policy.teaching_choices[0]&&
                      (teacher.career_time.ticks[career::work_time::index(13)]==i),"actual scheduler reserves idle teaching, no phantom work");
                ++w.tick;project_labor::Scope projects;policy.apply_knowledge_choices(w,projects);
                work_accident::Capture work;
                const auto e=d::advance(w,k);
                const auto earned=credit+6000*level,prior=credit;credit=earned%10000;saved+=earned/10000;
                check(e.kind==d::EventKind::taught&&e.founder==learner.id&&e.tech==d::fire&&
                      bool(d::holder_at(k,learner.id)->known&d::tech_bit(d::fire))&&
                      teacher.career_time.ticks[career::work_time::index(13)]==i+1&&
                      !learner.career_time.last_tick&&work.pending().work.size()==1&&work.pending().work[0].role==13&&
                      k.teaching_credit==credit&&k.teaching_interval==60-earned/10000&&
                      evidence.rows.back().teacher_id==teacher.id&&evidence.rows.back().teacher_level==level&&
                      evidence.rows.back().teaching_credit_before==prior&&
                      evidence.rows.back().teaching_credit_after==credit&&project_labor::blocked(w,teacher.id)&&project_labor::blocked(w,learner.id),
                      "actual paid teacher and learner, deterministic fractional cadence");
                if(i==1){
                    const auto bytes=storage::lab_research_state::encode(w,k,d::normal_cadence);
                    auto restored=storage::lab_research_state::decode(bytes,w,d::normal_cadence);
                    k=std::move(restored->knowledge);
                    check(storage::lab_research_state::encode(w,k,d::normal_cadence)==bytes&&
                          k.teaching_credit==credit,"actual teaching carry survives checkpoint");
                }
                check(d::teach(w,k).kind==d::EventKind::none,"same tick cannot teach twice");
            }
            check(saved==3*level&&!credit&&teacher.career_time.occupation==13,"all five levels preserve exact cumulative benefit");
            // No remaining local learner -> no offer; actual level loss
            // permits older informal instruction but cannot pay teacher.
            w.descendants[5].x=30;w.tick=k.last_teaching+k.teaching_interval-1;
            check(!d::new_teaching_pressure(w,k,teacher,nullptr),"no learner no teaching vacancy");
            add(w,6);auto* a=d::reserve_annual(k,0,d::oral_teaching);a->level=0;
            check(!d::new_teaching_pressure(w,k,teacher,nullptr),"lost retained level cannot advertise paid teaching");
            ++w.tick;project_labor::Scope projects;work_accident::Capture work;
            check(d::teach(w,k).kind==d::EventKind::taught&&work.pending().work.empty()&&
                  teacher.career_time.ticks[career::work_time::index(13)]==5&&k.teaching_interval==60,
                  "existing informal knowledge transfer remains without paid tech benefit");
        }
        if(argc==2){
            namespace fs=std::filesystem;
            const fs::path root=argv[1];
            check(fs::is_directory(root)&&fs::is_empty(root),"empty actual writer fixture");
            fs::create_directory(root/"a");fs::create_directory(root/"b");
            d::research_sink=nullptr;d::research_context=nullptr;
            auto s=fixture(1);auto& w=s->world;auto& k=s->knowledge;
            struct Names {std::string display(std::uint64_t id) const{return "Pixel "+std::to_string(id);}};
            std::uint64_t split=0;
            for(unsigned i=0;i<2;++i){
                const auto folder=root/(i?"b":"a");add(w,i+1);++w.tick;
                lab::ResearchEvidence writer((folder/"seed-47").string());
                std::ofstream events(folder/"seed-47.events.csv");
                events<<"tick,event_kind,technology,pixel_id,name_v1,technology_name\n";
                project_labor::Scope projects;work_accident::Capture work;
                check(d::teach(w,k).kind==d::EventKind::taught&&work.pending().work.size()==1,
                      "actual paid teacher writer");
                writer.drain(events,Names{});writer.flush();events.flush();
                if(!i){
                    split=w.tick;
                    const auto bytes=storage::lab_research_state::encode(w,k,d::normal_cadence);
                    auto restored=storage::lab_research_state::decode(bytes,w,d::normal_cadence);
                    k=std::move(restored->knowledge);
                    w.descendants[1].x=30;w.tick=k.last_teaching+k.teaching_interval-1;
                }
            }
            // Controlled death-record codec fixture from the actual paid teacher.
            // This proves durable role identity, not a new mortality event.
            namespace history=storage::lab_full_history;
            static_assert(history::record_bytes==576&&history::version==11);
            auto citizen=w.descendants[0];citizen.parent1=1;citizen.parent2=2;
            citizen.health=0;citizen.thirst=100;
            const history::Segment segment{123,w.seed,0,{{citizen,w.tick+1,DeathCause::dehydration}}};
            const auto history_bytes=history::encode(segment);
            const auto decoded=history::decode(history_bytes,123);
            check(decoded.records[0].citizen.career_time.ticks[career::work_time::index(13)]==2&&
                  decoded.records[0].citizen.career_time.occupation==13,"paid teacher archive retains actual role");
            fs::create_directory(root/"checkpoint");
            std::ofstream binary(root/"checkpoint"/"lab-history-0.pglh",std::ios::binary);
            binary.write(reinterpret_cast<const char*>(history_bytes.data()),history_bytes.size());binary.close();
            check(bool(binary),"actual teacher archive fixture");
            std::ofstream bounds(root/"bounds.txt");bounds<<split<<' '<<w.tick<<'\n';bounds.close();
            check(bool(bounds),"actual writer bounds");
        }
        std::cout<<"PASS real oral instruction discovery, teacher work, five-level cadence, loss, checkpoint\n";
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
