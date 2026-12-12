#include "../tools/lab_full_profile.hpp"
#include "../storage/lab_infrastructure_component.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
namespace c=storage::lab_infrastructure;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
template<class F>static void rejects(F f,const char* why){
    try{f();}catch(const std::exception&){return;}
    throw std::runtime_error(why);
}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
static void check_expansion(){
    auto w=std::make_unique<World>();
    construction::State sites{};
    storage::State reserve{};
    auto& first=sites.sites[construction::store];
    auto& second=sites.sites[construction::store_slot(1)];
    first.stage=construction::Stage::complete;first.tile=width+1;
    w->founders[0].x=1;w->founders[0].y=1;
    w->founders[1].x=3;w->founders[1].y=1;
    w->tiles[width+3].wood=6;w->tiles[width+3].stone=3;
    check(construction::additional_store_needed(*w,sites,width+3),"unserved resident admits expansion");
    second.stage=construction::Stage::complete;second.tile=width+3;
    storage::refresh_goal(*w,sites,reserve);
    check(reserve.target==6&&storage::local_state(reserve,1).target==6,"independent local targets");
    auto& extra=storage::local_state(reserve,1);
    extra.deposited=1;extra.balance=1;
    check(storage::batches::add(extra.lots,100),"second reserve fixture");
    w->founders[0].hunger=20;w->founders[0].action=Action::idle;
    w->founders[1].hunger=20;w->founders[1].action=Action::idle;
    const storage::ReserveFood meals{sites,reserve};
    check(!meals(*w,w->founders[0])&&extra.balance==1,"remote reserve denied");
    check(meals(*w,w->founders[1])&&!extra.balance&&extra.withdrawn==1&&
          !reserve.withdrawn&&storage::valid_sites(reserve,sites),"second local reserve consumed");
    w->founders[0].x=w->founders[1].x=2;
    storage::refresh_goal(*w,sites,reserve);
    check(reserve.target+extra.target==12,"overlap does not duplicate demand");
    second.stage=construction::Stage::building;
    check(!storage::valid_sites(reserve,sites),"unfinished store cannot own historical food");
    // Existing paid construction covers shared demand for planning only.
    check(!construction::additional_store_needed(*w,sites,width+2,2),
          "funded stores prevent duplicate expansion");
    w->descendant_count=1;
    auto& resident=w->descendants[0];resident.x=8;resident.y=1;
    const auto third=construction::store_slot(2);
    check(construction::additional_store_needed(*w,sites,width+8,2),
          "unserved third locality permits expansion");
    sites.sites[third].stage=construction::Stage::complete;
    sites.sites[third].tile=width+8;
    const auto targets=construction::store_targets(*w,sites);
    check(targets[2]==storage::rules::coverage&&targets[1]==0,
          "completed third site supplies only its own demand");
    // Shared coverage overflows one store into another without inventing
    // capacity or duplicating demand; all four stores can be addressed.
    second.stage=construction::Stage::complete;
    w->descendant_count=12;
    for(unsigned i=0;i<12;++i){w->descendants[i].x=2;w->descendants[i].y=1;}
    auto& fourth=sites.sites[construction::store_slot(3)];
    fourth.stage=construction::Stage::complete;fourth.tile=width+9;
    const auto overlap=construction::store_targets(*w,sites);
    check(overlap[0]+overlap[1]==14*storage::rules::coverage&&
          overlap[0]<=storage::capacity&&overlap[1]<=storage::capacity&&
          !overlap[2]&&!overlap[3],"shared demand rerouted within real capacities");
}
static void check_local_construction_demand(){
    auto w=std::make_unique<World>();
    construction::State sites{};
    auto& first=sites.sites[construction::hut];
    first.stage=construction::Stage::complete;first.tile=width+1;
    w->founders[0].x=w->founders[1].x=1;
    w->founders[0].y=w->founders[1].y=1;
    unsigned extra=construction::kind_count;
    check(construction::kind_at(extra)==construction::hut,"existing housing slot");
    // Distant residents do not justify a redundant house in the old catchment.
    w->descendant_count=1;w->descendants[0].x=40;w->descendants[0].y=1;
    check(!construction::additional_local_site_needed<construction::hut,1+construction::extra_huts,
          construction::housing_capacity>(*w,sites,extra,width+2),"remote population not local demand");
    w->descendants[0].x=2;
    check(construction::additional_local_site_needed<construction::hut,1+construction::extra_huts,
          construction::housing_capacity>(*w,sites,extra,width+2),"actual uncovered resident");
    sites.sites[extra].stage=construction::Stage::building;sites.sites[extra].tile=width+2;
    check(!construction::additional_local_site_needed<construction::hut,1+construction::extra_huts,
          construction::housing_capacity>(*w,sites,extra+1,width+3),"funded house covers planning demand");
    const auto field=construction::field_slot(0),next=construction::field_slot(1);
    sites.sites[field].stage=construction::Stage::complete;sites.sites[field].tile=width+3;
    w->descendant_count=3;
    for(unsigned i=0;i<3;++i){w->descendants[i].x=3;w->descendants[i].y=1;}
    check(construction::additional_local_site_needed<construction::field,construction::field_count,
          construction::field_planning_capacity>(*w,sites,next,width+4),"local cultivation demand");
    sites.sites[next].stage=construction::Stage::building;sites.sites[next].tile=width+4;
    check(!construction::additional_local_site_needed<construction::field,construction::field_count,
          construction::field_planning_capacity>(*w,sites,construction::field_slot(2),width+5),
          "funded field covers planning demand");
}
static void check_paid_expansion(){
    auto state=std::make_unique<integrated::State>();
    auto& w=state->world;auto& sites=state->sites;auto& knowledge=state->knowledge;
    w.tick=20*ticks_per_year;w.descendant_count=1;w.next_citizen_id=4;
    auto& builder=w.descendants[0];
    builder.id=3;builder.birth_tick=1;builder.x=3;builder.y=1;
    builder.personality.fill(50);builder.action=Action::idle;
    auto* holder=discovery::insert_holder(knowledge,builder.id);
    check(holder!=nullptr,"storage knowledge holder");
    holder->community=0;knowledge.community_count=1;knowledge.communities[0].id=7;
    auto* learned=discovery::reserve_annual(knowledge,0,discovery::food_storage);
    check(learned!=nullptr,"sparse storage knowledge record");
    learned->level=1;learned->historical_max=1;
    auto& first=sites.sites[construction::store];
    first.stage=construction::Stage::complete;first.tile=width+1;
    first.started=1;first.finished=first.last_work=2;
    first.work=static_cast<std::uint8_t>(construction::blueprints[construction::store].work);
    const auto slot=construction::store_slot(1);
    auto& tile=w.tiles[construction::location(builder)];tile.food=100;
    const auto& bp=construction::blueprints[construction::store];
    tile.wood=bp.wood;tile.stone=bp.stone;
    sites.pending_builder=builder.id;sites.pending_slot=static_cast<std::uint16_t>(slot);
    check(construction::admit_next(w,knowledge,sites).kind==construction::EventKind::started&&
          !tile.wood&&!tile.stone,"actual expansion consumes materials");
    for(unsigned i=0;i<bp.work;++i){
        ++w.tick;
        work_accident::Capture work;
        (void)construction::progress(w,knowledge,sites,slot);
        check(work.pending().work.size()==1&&work.pending().work.front().actor==builder.id&&
              work.pending().work.front().role==unsigned(career::registry::Role::builder),
              "each actual building action has shared hazard provenance");
    }
    check(builder.career_time.ticks[career::work_time::index(2)]==bp.work&&
          builder.career_time.occupation==2,"actual building labor establishes career");
    check(sites.sites[slot].stage==construction::Stage::complete,"paid expansion completes");
    w.tick+=storage::goal::survey_interval-w.tick%storage::goal::survey_interval;
    storage::refresh_goal(w,sites,state->reserve);
    // Check all retained levels against the approved whole-tick schedule.
    learned->level=learned->historical_max=5;
    constexpr std::uint64_t expected_life[]{240,242,244,247,249,252};
    for(unsigned level=0;level<=5;++level){
        check(storage::batches::unified_fresh_life(level)==expected_life[level]&&
              discovery::retained_research_complexity(discovery::food_storage,level)==-50*int(level)&&
              discovery::retained_research_complexity(discovery::stone_tools,level)==-50*int(level),
              "unified storage and research counterweight remain consistent");
    }
    work_accident::Capture exposure;
    check(storage::deposit(w,sites,state->reserve,builder,&knowledge)&&tile.food==99&&
          !state->reserve.balance&&storage::local_state(state->reserve,1).balance==1&&
          exposure.pending().work.size()==1,"paid food reaches only the second store");
    const auto deadline=w.tick+252;
    check(storage::local_state(state->reserve,1).lots.expiry[0]==deadline,
          "actual second store uses retained level-five preservation");
    const auto bytes=c::encode_external(*state);
    auto restored=c::decode(bytes,w,knowledge);
    check(storage::local_state(restored->reserve,1).balance==1&&
          storage::local_state(restored->reserve,1).lots.count==1&&
          storage::local_state(restored->reserve,1).lots.expiry[0]==deadline,
          "second store and its actual deadline survive infrastructure codec");
    c::install(*state,*restored);
    check(c::encode_external(*state)==bytes,"second store exact checkpoint roundtrip");
    // Actual repair, not a lesson or a journey, earns the new career credit.
    const auto hut_slot=construction::hut;
    auto& hut=sites.sites[hut_slot];
    hut.stage=construction::Stage::complete;hut.tile=construction::location(builder);
    hut.finished=w.tick-20*infrastructure::wear_interval;hut.started=hut.finished-40;
    hut.last_work=hut.finished;hut.work=40;
    auto* shelter_tech=discovery::reserve_annual(knowledge,0,discovery::shelter);
    check(shelter_tech!=nullptr,"shelter knowledge record");
    shelter_tech->level=1;shelter_tech->historical_max=1;
    check(infrastructure::sync_shelters(state->shelter_conditions,sites,w.tick+1),"real shelter wear");
    builder.action=Action::idle;tile.wood=2;tile.stone=2;
    work_accident::Capture repair_exposure;
    check(infrastructure::maintain(w,knowledge,sites,state->shelter_conditions,state->upkeep,builder),
          "actual local shelter repair");
    const auto repair_tick=w.tick+1;
    check(builder.career_time.ticks[career::work_time::index(1)]==1&&
          builder.career_time.last_tick==repair_tick&&builder.career_time.occupation==2&&
          state->shelter_conditions[hut_slot].last_repair==repair_tick&&
          tile.wood==1&&tile.stone==1&&repair_exposure.pending().work.size()==1&&
          repair_exposure.pending().work.front().role==1&&
          repair_exposure.pending().work.front().tick==repair_tick,
          "repair cost, supplemental career, and committed hazard tick");
    builder.action=Action::idle;
    check(!infrastructure::maintain(w,knowledge,sites,state->shelter_conditions,state->upkeep,builder)&&
          tile.wood==1&&tile.stone==1,"duplicate repair cannot debit or earn credit");
    // Ruin releases the supplemental responsibility, not the builder's
    // primary profession or previously earned maintenance time.
    w.tick=repair_tick;
    check(state->upkeep.roles[hut_slot].manager==builder.id,"actual shelter responsibility");
    w.tick+=100*infrastructure::wear_interval;
    check(infrastructure::sync_shelters(state->shelter_conditions,sites,w.tick),"physical ruin");
    infrastructure::reconcile_roles(w,knowledge,sites,state->shelter_conditions,state->upkeep.roles);
    check(!state->upkeep.roles[hut_slot].manager&&builder.career_time.occupation==2&&
          builder.career_time.ticks[career::work_time::index(1)]==1,
          "supplemental shelter closure preserves primary and experience");
}
#endif
int main(){
    try{
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        check_expansion();
        check_local_construction_demand();
        check_paid_expansion();
#ifdef PG_STORAGE_FIXTURE_ONLY
        std::cout<<"PASS unified physical storage expansion and persistence\n";
        return 0;
#endif
#endif
        auto sim=std::make_unique<integrated::Simulation>();
        check(sim->create(1),"actual world admitted");
        const auto empty=c::encode(sim->state());
        auto x=c::decode(empty,sim->state().world,sim->state().knowledge);
        auto state=std::make_unique<integrated::State>(sim->state());
        c::install(*state,*x);
        check(c::encode(*state)==empty,"initial state roundtrip");
        // Controlled nondefault storage fixture: existing physical food,
        // not invented population or knowledge. Model a paid deposit.
        for(unsigned i=0;i<600;++i)
            check(world_step::step(*sim,60),"real initial world tick");
        *state=sim->state();
        auto& f=state->reserve;
        // Select a real remaining land-food stock after the 600-tick run.
        // Tile zero is not guaranteed to retain food: it may be ocean or
        // may have been consumed by the simulation. Do not fabricate stock.
        std::size_t stock_tile=state->world.tiles.size();
        for(std::size_t i=0;i<state->world.tiles.size();++i) {
            const auto& candidate=state->world.tiles[i];
            if(candidate.surface==Surface::land&&candidate.water_body_id==0&&
               candidate.food>=2) {
                stock_tile=i;
                break;
            }
        }
        check(stock_tile<state->world.tiles.size(),
              "fixture has no remaining land food stock for a real deposit");
        auto& tile=state->world.tiles[stock_tile];
        tile.food-=2;f.deposited=2;f.balance=1;f.target=12;f.refilling=true;
        check(storage::batches::add(f.lots,840),"real food batch");
        f.drying_ready=660;f.drying_fuel=1;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        f.drying_expiry=4260;
#endif
        const auto bytes=c::encode(*state);
        x=c::decode(bytes,state->world,state->knowledge);
        check(x->reserve.lots.expiry[0]==840&&x->reserve.drying_ready==660&&
              x->reserve.target==12&&x->reserve.refilling,"expiry and drying state preserved");
        auto bad=bytes;bad.back()^=1;
        rejects([&]{(void)c::decode(bad,state->world,state->knowledge);},"corrupt CRC rejected");
        ++state->world.tick;
        rejects([&]{(void)c::decode(bytes,state->world,state->knowledge);},"foreign tick rejected");
        --state->world.tick;
        auto twin=std::make_unique<integrated::State>(*state);
        c::install(*twin,*x);
        check(c::encode(*twin)==bytes,"nondefault exact roundtrip");
        // Actual existing food-store transactions execute across both
        // deadlines. Resume at the same calendar and compare conservation.
        for(auto tick:{660ull,840ull,4260ull}){
            while(state->world.tick<tick){
                ++state->world.tick;++twin->world.tick;
                exceptional::Event a{},b{};
                check(exceptional::advance(state->world,state->falls,a)&&
                      exceptional::advance(twin->world,twin->falls,b),"annual schedule continues");
            }
            storage::advance_batches(tick,state->reserve);
            storage::advance_batches(tick,twin->reserve);
            check(c::encode(*state)==c::encode(*twin),"identical food expiry and drying replay");
        }
        check(state->reserve.balance==0&&state->reserve.dried==1&&
              state->reserve.spoiled==2,"both real batches expire once");
        ++state->reserve.deposited;
        rejects([&]{(void)c::encode(*state);},"invalid food ledger rejected");
        std::cout<<"PASS lab infrastructure storage and food deadline replay bytes="<<bytes.size()<<'\n';
        return 0;
    }catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<'\n';return 1;}
}
