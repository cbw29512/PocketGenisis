// Exercise the actual current profile, not legacy comparison coefficients.
#define PG_LAB_MVP_WIRING_EXPERIMENT
#define PG_CONFLICT_GATE_FACES 500
#define PG_CONFLICT_ESCALATION_FACES 500
#define PG_CONFLICT_MAX_DAMAGE 100
#include "../tools/lab_full_profile.hpp"
#include "../core/integrated_world.hpp"
#include "../core/disease.hpp"
#include "../core/water_treatment.hpp"
#include "../storage/lab_citizen_fields.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* what){if(!ok)throw std::runtime_error(what);}
static bool collect(void* context,const water_treatment::Receipt& r) noexcept {
    *static_cast<water_treatment::Receipt*>(context)=r;return true;
}
static void capture(void* context,const DiseaseRollEvidence& r) noexcept {
    *static_cast<DiseaseRollEvidence*>(context)=r;
}
int main(){
    try{
        static_assert(probability::ordinary_runtime_version==2);
        for(unsigned level=0;level<=5;++level){
            const auto mod=probability::operating_level(level);
            check(mod.benefit==int(level*100)&&mod.counterweight==int(level*50),"ordinary modifier scale");
            for(unsigned i=0;i<discovery::tech_count;++i)
                check(discovery::retained_research_complexity(static_cast<discovery::Tech>(i),level)==-mod.counterweight,
                      "ordinary research exception");
            check(annual_research::research_complexity_modifier(level,100)==0,"AI exception lost");
            check(storage::batches::unified_fresh_life(level)==240+240*level/100,"storage scale drift");
        }
        auto w=std::make_unique<World>();w->seed=42;w->descendant_count=2;w->next_citizen_id=5;
        w->descendants[0].id=3;w->descendants[1].id=4;auto& c=w->descendants[0];
        water_treatment::Receipt actual{};water_treatment::sink=collect;water_treatment::context=&actual;
        DiseaseRollEvidence draw{};disease_roll_sink=capture;disease_roll_sink_context=&draw;
        for(unsigned level=1;level<=5;++level){
            w->tick=2*level;w->tiles[0].wood=2;c.pending_water={w->tick+1,7,1,2,0};
            water_treatment::Scope treatment(w->tick+1);
            check(water_treatment::pay(*w,c,w->descendants[1],1,level,0),"actual paid prevention failed");
            check(actual.level==level&&actual.wood_before==2&&actual.wood_after==1&&w->tiles[0].wood==1,
                "treatment did not pay existing resource");
            check(c.pending_water.prevention_faces==level*100&&pollution_exposure::valid_pending(c),"pending benefit overflow or mismatch");
            storage::Writer bytes;storage::lab_biology::citizen_fields(bytes,c);
            check(bytes.bytes.size()==storage::lab_biology::citizen_bytes,"Citizen wire width drift");
            storage::Reader reader{bytes.bytes,0,bytes.bytes.size()};Citizen restored{};
            storage::lab_biology::citizen_fields(reader,restored);
            check(reader.pos==bytes.bytes.size()&&restored.pending_water.prevention_faces==level*100,
                "paid treatment benefit did not survive actual codec");
            check(!water_treatment::pay(*w,c,w->descendants[1],1,level,0),"double treatment accepted");
            ++w->tick;
            check(water_treatment::reduction(*w,2,0)==level*100&&water_treatment::reduction(*w,2,1)==0,
                  "water benefit leaked to other strain");
            (void)observed_disease_roll(*w,50,DiseaseRollKind::introduction_exposure,0,c.id,100,level*100);
            check(draw.chance==1&&draw.prevention_faces==level*100,"eligible uncertain treatment forced disease impossible");
            (void)observed_disease_roll(*w,800,DiseaseRollKind::introduction_exposure,0,c.id,100,level*100);
            check(draw.chance==800-level*100,"actual threshold did not consume shared scale");
        }
        water_treatment::sink=nullptr;water_treatment::context=nullptr;
        disease_roll_sink=nullptr;disease_roll_sink_context=nullptr;
        check(probability::prevention_adjusted(0,500)==0&&probability::prevention_adjusted(10000,500)==10000,
            "true impossible/certain baseline modified");
        std::cout<<"PASS unified ordinary modifiers all technologies, paid treatment levels and chance bounds\n";
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
