#pragma once
#include "livestock_planning.hpp"
#include "tick_phase_profile.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "hide_work_runtime.hpp"
#include "cordage_runtime.hpp"
#include "clothing_runtime.hpp"
#include "material_handoff.hpp"
#include "material_work_claims.hpp"
#include "military_production_schedule.hpp"
#include "military_admission.hpp"
#include "military_practice.hpp"
#include "military_service_reconciliation.hpp"
#include "military_supply_schedule.hpp"
#include "military_replacement.hpp"
#include "military_guard.hpp"
#include "spectrum_disaster.hpp"
#endif
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
#include "injury_runtime.hpp"
#include "medical_work.hpp"
#endif
#ifdef PG_LAB_CONFLICT_RUNTIME_EXPERIMENT
#include "local_conflict_runtime.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "polity_hostility.hpp"
#endif
#endif
#ifdef PG_LAB_WORK_ACCIDENT_EXPERIMENT
#if defined(PG_LAB_PREDATOR_RUNTIME_EXPERIMENT) && !defined(PG_LAB_COMBINED_HAZARD_EXPERIMENT)
#error "Combined wilderness and occupational hazards require an explicit candidate profile"
#endif
#include "work_accident_runtime.hpp"
#endif
#ifdef PG_LAB_PREDATOR_RUNTIME_EXPERIMENT
#include "predator_runtime.hpp"
#endif
#ifdef PG_GARDEN_SANCTUARY_PROBE
#include "founder_policy.hpp"
#endif
#include "wildlife_food.hpp"
#ifdef PG_BUILDING_UPKEEP_PROBE
#include "building_upkeep.hpp"
#endif
#ifdef PG_SETTLED_FOUNDER_PROBE
#include "settled_founder.hpp"
#endif
#ifdef PG_MANURE_PROBE
#include "manure_work.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "manure_paid_work.hpp"
#endif
#endif

#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "prospecting_runtime.hpp"
#include "water_finder.hpp"
#include "waste_handler.hpp"
#include "forager.hpp"
#include "animal_tracking.hpp"
#include "cooperative_hunting.hpp"
#include "seasonal_observation.hpp"
#include "migration_routes.hpp"
#include "carrying_runtime.hpp"
#endif

namespace genesis::livestock {
#ifdef PG_HABITAT_ECOLOGY_PROBE
template<class Renewal> inline wildlife::AnyHabitat habitat_for(const Renewal&) noexcept {return {};}
#endif
struct Work : multi_field::Work {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    wildlife::Wildlife& wild;
#else
    const wildlife::Wildlife& wild;
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    State& animals;
#else
    const State& animals;
#endif
    mutable std::uint64_t handler{};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    terrain_resources::State* geology{};
    const freshwater::State* route_fish{};
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // The pen and its four cardinal supply/capture tiles are real work sites.
    mutable material_work::LocalClaims<5*construction::enclosure_count> herd_workers{};
    mutable std::array<unsigned,5*construction::enclosure_count> herd_pen{};
    mutable material_work::Claims material_workers{},cordage_workers{},clothing_workers{},handoff_workers{};
    // Each deposit uses one actual vacant portion slot. One additional
    // candidate allows the incumbent to join after earlier helper claims.
    struct StoreClaims {
        std::array<std::uint64_t,storage::capacity+1> actors{};
        unsigned count{};
    };
    mutable std::array<StoreClaims,construction::store_count> store_workers{};
    mutable clothing::runtime::Requests clothing_requests{};
    mutable material_demand::Index material_pressure{};
    // Stable IDs survive ordinary mortality compaction before late
    // research/teaching. Do not confuse two idle commitments.
    mutable std::array<std::uint64_t,descendant_capacity> knowledge_choices{};
    mutable std::bitset<descendant_capacity> teaching_choices{};
    mutable unsigned knowledge_count{};
    mutable cooperative_hunting::Claims hunting_workers{};
    mutable std::array<std::uint64_t,construction::store_count> seasonal_workers{};
    bool claim_knowledge(const Citizen& c,bool teaching) const noexcept {
        if(knowledge_count>=knowledge_choices.size())return false;
        knowledge_choices[knowledge_count]=c.id;teaching_choices[knowledge_count]=teaching;
        ++knowledge_count;return true;
    }
    void apply_knowledge_choices(const World& w,project_labor::Scope& scope) const noexcept {
        for(unsigned i=0;i<knowledge_count;++i)
            scope.prefer(w,knowledge_choices[i],teaching_choices[i]);
    }
#endif
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
    injury::runtime::Registry* wounds{};
#endif
#ifdef PG_MANURE_PROBE
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    struct SoilClaim {std::uint64_t actor{};manure::Task task{};};
    mutable std::array<SoilClaim,manure::cargo::slots> soil_workers{};
    mutable unsigned soil_count{};
    bool soil_reserved(std::uint64_t actor) const noexcept {
        for(unsigned i=0;i<soil_count;++i)if(soil_workers[i].actor==actor)return true;
        return false;
    }
#else
    mutable std::uint64_t soil_worker{};
    mutable manure::Task soil_task{};
#endif
#endif
#ifdef PG_BUILDING_UPKEEP_PROBE
    infrastructure::Shelters* conditions{};
    infrastructure::Upkeep* upkeep{};
#endif
#ifdef PG_SETTLED_FOUNDER_PROBE
    const housing::State* residences{};
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    unsigned local_store_offer(const World& w,const Citizen& c,bool incumbent_only,
                               unsigned& pressure) const noexcept {
        pressure=0;
        if(c.id<3||!discovery::actor_knows(research,c,discovery::food_storage))
            return construction::store_count;
        career::EqualChoices<construction::store_count> ties{};
        for(unsigned i=0;i<construction::store_count;++i){
            const auto& stock=storage::local_state(reserve,i);
            const auto& site=sites.sites[construction::store_slot(i)];
            const bool incumbent=c.id==multi_field::store_position(farms,i).manager;
            if(incumbent!=incumbent_only||!storage::can_deposit_at(w,site,stock,c))continue;
            const auto& claims=store_workers[i];
            const auto occupied=stock.balance+storage::pending(stock);
            const auto limit=std::min(stock.target,storage::capacity);
            if(occupied>=limit||claims.count>=claims.actors.size()||
               (claims.count>=limit-occupied&&!incumbent))continue;
            const auto need=career::shortage_bps(limit,occupied+claims.count);
            if(need>pressure){pressure=need;ties.clear();}
            if(need==pressure)ties.add(i);
        }
        return ties.select(w.seed,c.id,w.tick+1,UINT64_C(0x53544f5245544945),construction::store_count);
    }
    bool claim_store(const Citizen& c,unsigned store) const noexcept {
        if(store>=store_workers.size())return false;
        auto& claims=store_workers[store];
        if(claims.count>=claims.actors.size())return false;
        claims.actors[claims.count++]=c.id;return true;
    }
    unsigned local_herd_offer(const World& w,const Citizen& c,unsigned& pressure) const noexcept {
        pressure=0;
        if(!herd_workers.room(construction::location(c)))return construction::enclosure_count;
        career::EqualChoices<construction::enclosure_count> ties{};
        for(unsigned i=0;i<construction::enclosure_count;++i){
            if(multi_field::herder_position(farms,i).manager)continue;
            const auto& local=local_state(animals,i);
            const auto task=choose(w,research,sites,wild,local,c,true,i);
            const auto need=task_pressure(w,sites,local,i,task);
            if(!need||need<pressure)continue;
            if(need>pressure){pressure=need;ties.clear();}
            ties.add(i);
        }
        return ties.select(w.seed,c.id,w.tick+1,UINT64_C(0x484552444f464652),construction::enclosure_count);
    }
    enum class MaterialTask : unsigned { none,clothing,handoff,hide,binding,seek_hide };
    struct MaterialOffer {
        MaterialTask task{};
        unsigned pressure{},x{},y{};
        std::uint64_t recipient{};
    };
    MaterialOffer local_material_offer(World& w,const Citizen& c) const noexcept {
        if(c.x>=width||c.y>=height)return {};
        const auto tile=unsigned(c.y)*width+c.x;
        std::uint64_t worker=0,recipient=0;
        if(clothing_workers.room(tile)&&clothing::runtime::eligible(w,research,c,sanctuary)&&
           clothing::runtime::plan(wild.raw_hides,tile,w.tiles[tile].stone).ready&&
           clothing::runtime::reserve(wild.raw_hides,w,research,c,sanctuary,clothing_requests,worker,recipient,
                multi_field::material_market(w,research,sites,farms,c)))
            return {MaterialTask::clothing,career::scale,0,0,recipient};
        if(handoff_workers.room(tile)&&clothing::runtime::eligible(w,research,c,sanctuary)&&
           material_handoff::plan(wild.raw_hides,w,c,sanctuary).kind!=material_handoff::Kind::none)
            return {MaterialTask::handoff,career::scale};
        // Competing actual intermediate-stock shortages use the same D100
        // work selector. Probe on a copy: a rejected path/movement never
        // changes the person or earns material credit.
        unsigned hide_pressure=0,binding_pressure=0;
        std::uint64_t hide=0,binding=0;
        Citizen probe=c;
        const bool hide_ready=material_workers.room(tile)&&
            hides::runtime::reserve_or_seek(wild.raw_hides,w,research,probe,sanctuary,hide,material_pressure,hide_pressure);
        const bool binding_ready=cordage_workers.room(tile)&&
            cordage::runtime::reserve(wild,w,research,c,sanctuary,binding,material_pressure,binding_pressure);
        if(!hide_ready&&!binding_ready)return {};
        bool choose_hide=hide_ready;
        if(hide_ready&&binding_ready){
            const auto factor=personality_policy::factor(personality_policy::Intent::work,c.personality);
            const std::array<career::LocalWorkOffer,2> offers{{
                {hide_pressure,50,factor,true},{binding_pressure,50,factor,true}}};
            choose_hide=career::choose_local_work(offers,w.seed,c.id,w.tick+1,
                UINT64_C(0x4d4154455249414c))==0;
        }
        return choose_hide?MaterialOffer{hide?MaterialTask::hide:MaterialTask::seek_hide,hide_pressure,probe.x,probe.y}:
                           MaterialOffer{MaterialTask::binding,binding_pressure};
    }
    bool claim_material(World& w,Citizen& c,const MaterialOffer& offer) const noexcept {
        const auto tile=construction::location(c);
        switch(offer.task){
            case MaterialTask::clothing:return clothing_workers.add(tile,c.id,offer.recipient);
            case MaterialTask::handoff:return handoff_workers.add(tile,c.id);
            case MaterialTask::hide:return material_workers.add(tile,c.id);
            case MaterialTask::binding:return cordage_workers.add(tile,c.id);
            case MaterialTask::seek_hide:return move_toward(w,c,offer.x,offer.y);
            default:return false;
        }
    }
    manure::Offer local_soil_offer(const World& w,const Citizen& c) const noexcept {
        return soil_count<soil_workers.size()&&!soil_reserved(c.id)?
            manure::offer(w,research,sites,farms,animals.organic,c):manure::Offer{};
    }
    bool claim_soil(World& w,Citizen& c,const manure::Offer& offer) const noexcept {
        if(!offer.pressure||soil_count>=soil_workers.size()||soil_reserved(c.id))return false;
        if(offer.task==manure::Task::none)return move_toward(w,c,offer.x,offer.y);
        soil_workers[soil_count++]={c.id,offer.task};return true;
    }
    bool claim_herd(const Citizen& c,unsigned pen) const noexcept {
        if(pen>=construction::enclosure_count||
           !herd_workers.add(construction::location(c),c.id))return false;
        herd_pen[herd_workers.count-1]=pen;return true;
    }
#endif
    // Sanctuary pointer is inherited from multi_field::Work, so nested
    // storage/construction/research reservations share the same footprint.
    bool research_paused(const World& w) const noexcept {
#ifdef PG_GARDEN_SANCTUARY_PROBE
        return discovery::economy_paused(research,&w,sanctuary);
#else
        (void)w;
        return discovery::economy_paused(research);
#endif
    }
    bool operator()(World& w,Citizen& c) const noexcept {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        // Only the actual incumbent is reserved; other workers continue.
        const auto building=construction::project_for(sites,c.id);
        if(building>=0){
            (void)construction::return_to_project(w,sites,c);return true;
        }
        if(discovery::ReserveWork{research,cadence,sanctuary}(w,c))return true;
        const auto project=construction::project_offer(w,research,sites,c,sanctuary);
        const bool project_ready=project<construction::site_count;
        const bool housing_offer=project_ready&&construction::kind_at(project)==construction::hut&&
            sites.sites[project].stage==construction::Stage::empty&&!multi_field::has_primary(farms,c.id);
        // Keep existing non-housing and funded-resume priority. New housing
        // competes with other real local work only for an unassigned adult.
        if(project_ready&&!housing_offer)return construction::claim_project(sites,c,project);
        if(c.id<3&&construction::ReserveWork{research,sites,cadence,sanctuary}(w,c))return true;
        unsigned store_pressure=0;
        const auto incumbent_store=local_store_offer(w,c,true,store_pressure);
        if(incumbent_store<construction::store_count)
            return claim_store(c,incumbent_store);
        const auto store=local_store_offer(w,c,false,store_pressure);
        const auto medical=wounds?injury::medical::offer(*wounds,w,research,c,sanctuary):injury::medical::Offer{};
        const bool medical_ready=medical.patient!=0;
        // Urgent aid still precedes discretionary work and cargo delivery.
        if(medical_ready&&medical.health<50)
            return injury::medical::treat(*wounds,w,research,c,sanctuary);
        const auto soil=local_soil_offer(w,c);
        const bool soil_ready=soil.pressure!=0;
        // Finish a real carried load before selecting a new discretionary job.
        // If no amendable field is accessible, do not block other work.
        if(soil_ready&&manure::cargo::held(animals.organic.cargoes,c.id))
            return claim_soil(w,c,soil);
        if(c.id>=3&&!multi_field::has_primary(farms,c.id)){
            unsigned farm_pressure=0,herd_pressure=0;
            const auto field=local_farm_offer(w,c,farm_pressure);
            const auto pen=local_herd_offer(w,c,herd_pressure);
            const bool farm_ready=field<construction::field_count;
            const bool store_ready=store<construction::store_count;
            const bool herd_ready=pen<construction::enclosure_count;
            const auto build_pressure=housing_offer?
                construction::housing_pressure_at(w,sites,construction::location(c)):0u;
            const bool build_ready=housing_offer&&build_pressure!=0;
            const bool prospect_ready=geology&&prospecting::eligible(w,*geology,research,sites,c,sanctuary);
            const auto prospect_pressure=prospect_ready?career::shortage_bps(terrain_resources::survey_ticks,
                geology->deposits[construction::location(c)].survey_progress):0u;
            const auto material=local_material_offer(w,c);
            const bool material_ready=material.task!=MaterialTask::none;
            const auto repair=conditions&&upkeep?infrastructure::maintenance_offer(w,research,sites,*conditions,c):
                infrastructure::RepairOffer{};
            const bool repair_ready=repair.slot<construction::site_count;
            const auto research_pressure=discovery::new_research_pressure(w,research,c,cadence,sanctuary);
            const bool research_ready=research_pressure!=0;
            const auto teaching_pressure=discovery::new_teaching_pressure(w,research,c,sanctuary);
            const bool teaching_ready=teaching_pressure!=0;
            const auto water=water_finder::offer(w,research,c,sanctuary);
            const bool water_ready=water.recipient!=0;
            const auto waste=waste_handler::offer(w,research,sites,animals.organic.pollution,c,sanctuary);
            const bool waste_ready=waste.destination_plus_one!=0;
            const auto forage=forager::offer(w,research,sites,reserve,wild,c,sanctuary);
            const bool forage_ready=forage.recipient!=0;
            const auto track=animal_tracking::offer(w,research,sites,reserve,wild,c,sanctuary);
            const bool track_ready=track.recipient!=0;
            const auto hunting=cooperative_hunting::offer(w,research,sites,reserve,farms,wild,c,sanctuary);
            const bool hunting_ready=hunting.pressure!=0;
            const auto observation=seasonal_observation::offer(w,research,sites,reserve,c,sanctuary,seasonal_workers);
            const bool observation_ready=observation.pressure!=0;
            const auto route=migration_routes::offer(w,research,sites,reserve,wild,c,sanctuary,route_fish);
            const bool route_ready=route.recipient!=0;
            const auto cargo=carrying::offer(w,research,sites,reserve,wild,c,sanctuary);
            const bool cargo_ready=cargo.kind!=carrying::Kind::none;
            // Preserve the existing single-opportunity fallback order.
            // Competing real local offers share the career dice owner.
            if(unsigned(farm_ready)+unsigned(store_ready)+unsigned(herd_ready)+unsigned(build_ready)+unsigned(prospect_ready)+unsigned(material_ready)+unsigned(medical_ready)+unsigned(repair_ready)+unsigned(research_ready)+unsigned(soil_ready)+unsigned(teaching_ready)+unsigned(water_ready)+unsigned(waste_ready)+unsigned(forage_ready)+unsigned(track_ready)+unsigned(hunting_ready)+unsigned(observation_ready)+unsigned(route_ready)+unsigned(cargo_ready)>1){
                const auto factor=personality_policy::factor(
                    personality_policy::Intent::work,c.personality);
                const std::array<career::LocalWorkOffer,19> offers{{
                    {farm_pressure,50,factor,farm_ready},
                    {store_pressure,50,store_ready?seasonal_observation::planning_factor(w,research,sites.sites[construction::store_slot(store)],storage::local_state(reserve,store),c,factor):factor,store_ready},
                    {herd_pressure,50,factor,herd_ready},
                    {build_pressure,50,factor,build_ready},
                    {prospect_pressure,50,factor,prospect_ready},
                    {material.pressure,50,factor,material_ready},
                    {medical.pressure,50,factor,medical_ready},
                    {repair.pressure,50,personality_policy::factor(personality_policy::Intent::maintain,c.personality),repair_ready},
                    {research_pressure,50,personality_policy::factor(personality_policy::Intent::research,c.personality),research_ready},
                    {soil.pressure,50,factor,soil_ready},
                    {teaching_pressure,50,personality_policy::factor(personality_policy::Intent::research,c.personality),teaching_ready},
                    {water.pressure,50,technology_effects::local_work_factor(factor,water.level),water_ready},
                    {waste.pressure,50,technology_effects::local_work_factor(factor,waste.level),waste_ready},
                    {forage.pressure,50,technology_effects::local_work_factor(factor,forage.level),forage_ready},
                    {track.pressure,50,factor,track_ready},
                    {hunting.pressure,50,technology_effects::local_work_factor(factor,hunting.level),hunting_ready},
                    {observation.pressure,50,personality_policy::factor(personality_policy::Intent::research,c.personality),observation_ready},
                    {route.pressure,50,technology_effects::local_work_factor(factor,route.level),route_ready},
                    {cargo.pressure,50,technology_effects::local_work_factor(factor,cargo.level),cargo_ready}}};
                const auto chosen_role=career::choose_local_work(offers,w.seed,c.id,w.tick+1,
                    UINT64_C(0x464f4f4443415245));
                if(chosen_role==0)return claim_field(c,field,false);
                if(chosen_role==1)return claim_store(c,store);
                if(chosen_role==2)return claim_herd(c,pen);
                if(chosen_role==3)return construction::claim_project(sites,c,project);
                if(chosen_role==4)return prospecting::work(w,*geology,research,sites,c,sanctuary);
                if(chosen_role==5)return claim_material(w,c,material);
                if(chosen_role==6)return injury::medical::treat(*wounds,w,research,c,sanctuary);
                if(chosen_role==7)return infrastructure::maintain(w,research,sites,*conditions,*upkeep,c);
                if(chosen_role==8)return claim_knowledge(c,false);
                if(chosen_role==9)return claim_soil(w,c,soil);
                if(chosen_role==10)return claim_knowledge(c,true);
                if(chosen_role==11)return water_finder::work(w,research,c,sanctuary);
                if(chosen_role==12)return waste_handler::work(w,research,sites,animals.organic.pollution,c,sanctuary);
                if(chosen_role==13)return forager::work(w,research,sites,reserve,wild,c,sanctuary);
                if(chosen_role==14)return animal_tracking::work(w,research,sites,reserve,wild,c,sanctuary);
                if(chosen_role==15)return hunting_workers.add(c.id);
                if(chosen_role==18)return carrying::work(w,research,sites,reserve,wild,c,sanctuary);
                if(chosen_role==17)return migration_routes::work(w,research,sites,reserve,wild,c,sanctuary,route_fish);
                if(chosen_role==16){seasonal_workers[observation.store]=c.id;return true;}
            }
            if(research_ready||teaching_ready)return claim_knowledge(c,teaching_ready);
            if(water_ready)return water_finder::work(w,research,c,sanctuary);
            if(waste_ready)return waste_handler::work(w,research,sites,animals.organic.pollution,c,sanctuary);
            if(forage_ready)return forager::work(w,research,sites,reserve,wild,c,sanctuary);
            if(track_ready)return animal_tracking::work(w,research,sites,reserve,wild,c,sanctuary);
            if(hunting_ready)return hunting_workers.add(c.id);
            if(cargo_ready)return carrying::work(w,research,sites,reserve,wild,c,sanctuary);
            if(route_ready)return migration_routes::work(w,research,sites,reserve,wild,c,sanctuary,route_fish);
            if(observation_ready){seasonal_workers[observation.store]=c.id;return true;}
        }
        if(housing_offer)return construction::claim_project(sites,c,project);
        if(store<construction::store_count)return claim_store(c,store);
#endif
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
        if(wounds&&injury::medical::treat(*wounds,w,research,c,sanctuary))return true;
#endif
#ifdef PG_BUILDING_UPKEEP_PROBE
        if(conditions&&upkeep&&
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
           !research_paused(w)&&construction::active(sites)<0&&
           !storage::ReserveWork{research,sites,reserve,cadence,sanctuary}(w,c)&&
#endif
           infrastructure::maintain(w,research,sites,*conditions,*upkeep,c))return true;
#endif
#ifdef PG_MANURE_PROBE
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(claim_soil(w,c,soil))return true;
#else
        if(soil_worker)return false;
        if(!handler&&!chosen&&
           !storage::ReserveWork{research,sites,reserve,cadence,sanctuary}(w,c)&&
           !research_paused(w)&&construction::active(sites)<0) {
            manure::Task task{};
            if(manure::seek(w,research,sites,farms,animals.organic,c,task)){
                if(task!=manure::Task::none){soil_worker=c.id;soil_task=task;}
                return true;
            }
        }
#endif
#endif
        if(productive(w,c)) return true;
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
        if(research_paused(w)||construction::active(sites)>=0) return false;
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(herd_workers.count<herd_workers.entries.size()){
            const auto source=construction::location(c);
            if(herd_workers.room(source)){
                for(unsigned pass=0;pass<2;++pass)
                    for(unsigned i=0;i<construction::enclosure_count;++i){
                        const bool incumbent=multi_field::herder_position(farms,i).manager==c.id;
                        if(incumbent!=(pass==0))continue;
                        if(choose(w,research,sites,wild,local_state(animals,i),c,true,i).task!=Task::none&&
                           claim_herd(c,i))return true;
                    }
            }
            // Select the nearest completed pen with an actual reachable task.
            // Probe on a copy so only the chosen movement is committed.
            int best=width+height;unsigned selected=construction::enclosure_count;
            for(unsigned i=0;i<construction::enclosure_count;++i){
                if(!ready_pen(w,sites,i))continue;
                Citizen probe=c;
                if(!seek_work(w,research,sites,wild,local_state(animals,i),probe,true,i))continue;
                const auto tile=sites.sites[construction::enclosure_slot(i)].tile;
                const int distance=std::abs(int(c.x)-int(tile%width))+std::abs(int(c.y)-int(tile/width));
                if(distance<best){best=distance;selected=i;}
            }
            if(selected<construction::enclosure_count&&
               seek_work(w,research,sites,wild,local_state(animals,selected),c,true,selected))return true;
        }
#else
        if(!handler&&!chosen) {
            if(choose(w,research,sites,wild,animals,c,true).task!=Task::none) {
                handler=c.id;return true;
            }
            if(seek_work(w,research,sites,wild,animals,c,true)) return true;
        }
#endif
#ifdef PG_SETTLED_FOUNDER_PROBE
        if(conditions&&residences&&settled_founder::prefer_home(w,sites,*conditions,*residences,c,home))
            return true;
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        // A real local assembly, transfer or input shortage may claim an
        // otherwise free worker; the paid transaction still commits later.
        if(claim_material(w,c,local_material_offer(w,c)))return true;
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(geology&&prospecting::work(w,*geology,research,sites,c,sanctuary))return true;
#endif
        return locality(w,c);
    }
};
template<class Renewal,class Validate=decltype(&valid_population),class OldAge=ExistingOldAge>
inline bool step_with_renewal(World& w,discovery::State& research,construction::State& sites,
                 storage::State& reserve,cooking::State& cooked,shelter::State& sheltered,
                 settlement::State& home,multi_field::State& farms,irrigation::State& water,
                 wildlife::Wildlife& wild,wildlife::Totals& ecology,State& animals,
                 Production& p,discovery::Event& re,construction::Event& ce,std::uint64_t cadence,
                 const Renewal& renewal,freshwater::State* fish=nullptr,bool fish_balance=false,
                 const hydrology::State* network=nullptr,
                 const shelter::ServiceSlots* shelter_slots=nullptr,const Validate& validate=valid_population
#ifdef PG_BUILDING_UPKEEP_PROBE
                 ,infrastructure::Shelters* conditions=nullptr,infrastructure::Upkeep* upkeep=nullptr
#endif
#ifdef PG_SETTLED_FOUNDER_PROBE
                 ,const housing::State* residences=nullptr
#endif
                 ,const OldAge& old_age={}
#ifdef PG_GARDEN_SANCTUARY_PROBE
                 ,const founder_policy::Sanctuary* sanctuary=nullptr
#endif
                 
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
                 ,injury::runtime::Registry* wounds=nullptr
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                 ,const event_spectrum::Proposal* disaster_proposal=nullptr
                 ,spectrum_disaster::Batch* disaster_batch=nullptr
                 ,military::equipment::Book* military_gear=nullptr
                 ,terrain_resources::State* geology=nullptr
#endif
                 ) noexcept {
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
    if(!wounds)return false;
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    const personality_development::parenthood::PriorScope prior_experience{
        disaster_proposal?spectrum_disaster::prior_disaster:nullptr,disaster_batch};
    const auto after_mortality=[&](World& world) noexcept {
        if(!disaster_proposal)return true;
        if(!disaster_batch||!sanctuary)return false;
        return spectrum_disaster::apply(world,*disaster_proposal,*sanctuary,*disaster_batch);
    };
#endif
#ifdef PG_GARDEN_SANCTUARY_PROBE
    const SanctuaryMovementScope boundary{w,sanctuary};
    [[maybe_unused]] const auto research_paused_now=[&]() noexcept {
        return discovery::economy_paused(research,&w,sanctuary);
    };
#else
    [[maybe_unused]] const auto research_paused_now=[&]() noexcept {
        return discovery::economy_paused(research);
    };
#endif
#ifdef PG_LAB_WORK_ACCIDENT_EXPERIMENT
    work_accident::Capture accident_exposures;
#endif
    [[maybe_unused]] const bool busy=research_paused_now()||construction::active(sites)>=0;
    [[maybe_unused]] const auto deposits=reserve.deposited;
    Work policy{{research,sites,reserve,farms,home,cadence},wild,animals};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    policy.geology=geology;policy.route_fish=fish;
    prospecting::Scope prospecting_pulse{w.tick+1};
#endif
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
    policy.wounds=wounds;
#endif
#ifdef PG_BUILDING_UPKEEP_PROBE
    policy.conditions=conditions;policy.upkeep=upkeep;
#endif
#ifdef PG_SETTLED_FOUNDER_PROBE
    policy.residences=residences;
#endif
#ifdef PG_GARDEN_SANCTUARY_PROBE
    policy.sanctuary=sanctuary;
#endif
    const wildlife::MealPolicy food{{research,sites,reserve,cooked},wild,ecology,fish};
#ifdef PG_LAB_WATER_TREATMENT_EXPERIMENT
    if(w.tick==UINT64_MAX)return false;
    water_treatment::Scope water_service{w.tick+1};
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    pollution_exposure::Scope pollution_service{w,animals.organic.pollution,sanctuary};
#endif
    // One sequence. The previous chain was livestock -> multi_field ->
    // storage -> construction -> step_world_observed. Snapshots of busy,
    // deposits and the active project are taken before the world tick,
    // and batch/goal updates sit between that snapshot and the tick,
    // matching the old nested captures.
#ifdef PG_FOOD_BATCH_PROBE
    storage::advance_batches(w.tick,reserve);
#endif
#ifdef PG_RESERVE_GOAL_PROBE
    storage::refresh_goal(w,sites,reserve);
#endif
    shelter::Recovery recovery{sites,sheltered,{},shelter_slots};
    re={};ce={};
    const bool building=construction::active(sites)>=0;
    using phase_profile::Phase;
    phase_profile::mark(Phase::survival);
    const auto observe=[](TickPhase phase) noexcept {
        switch(phase){
        case TickPhase::survival:phase_profile::mark(Phase::disease);break;
        case TickPhase::disease:phase_profile::mark(Phase::mortality);break;
        case TickPhase::mortality:phase_profile::mark(Phase::lifecycle);break;
        case TickPhase::lifecycle:phase_profile::mark(Phase::renewal);break;
        case TickPhase::renewal:phase_profile::mark(Phase::research_construction);break;
        case TickPhase::count:break;
        }
    };
#ifdef PG_GARDEN_SANCTUARY_PROBE
    if(!detail::step_world_observed(w,p,validate,observe,
            policy,food,recovery,renewal,old_age,
            founder_policy::MortalParentAdmission{},true,sanctuary
#ifdef PG_LAB_PREDATOR_RUNTIME_EXPERIMENT
            ,hazards::runtime::Wilderness{wild,sanctuary
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
                ,wounds
#endif
            }
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
            ,injury::runtime::Ceiling{*wounds}
#endif
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            ,after_mortality
#endif
            )) return false;
#else
    if(!detail::step_world_observed(w,p,validate,observe,
            policy,food,recovery,renewal,old_age)) return false;
#endif
#ifdef PG_LAB_WATER_TREATMENT_EXPERIMENT
    if(!water_service.good())return false;
#endif
#ifdef PG_D1000_RESEARCH_PROBE
    research.excluded_worker=building?sites.sites[static_cast<unsigned>(construction::active(sites))].builder:sites.pending_builder;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    project_labor::Scope projects;
    policy.apply_knowledge_choices(w,projects);
    // Early paid repair and care already spent their action on this tick.
    // They cannot be recruited for a new research or teaching assignment.
#ifdef PG_LAB_WORK_ACCIDENT_EXPERIMENT
    for(const auto& exposure:accident_exposures.pending().work)
        projects.reserve(w,exposure.actor);
#endif
    projects.reserve(w,sites.pending_builder);
    for(const auto& site:sites.sites)
        if(site.stage==construction::Stage::building)projects.reserve(w,site.builder);
    for(const auto& claims:policy.store_workers)
        for(unsigned i=0;i<claims.count;++i)projects.reserve(w,claims.actors[i]);
    for(unsigned i=0;i<policy.herd_workers.count;++i)projects.reserve(w,policy.herd_workers.entries[i].actor);
    for(const auto* claims:{&policy.material_workers,&policy.cordage_workers,&policy.clothing_workers,&policy.handoff_workers})
        for(unsigned i=0;i<claims->count;++i)projects.reserve(w,claims->entries[i].actor);
#ifdef PG_MANURE_PROBE
    for(unsigned i=0;i<policy.soil_count;++i)projects.reserve(w,policy.soil_workers[i].actor);
#endif
    for(auto id:policy.field_workers)projects.reserve(w,id);
    for(unsigned i=0;i<policy.hunting_workers.count;++i)projects.reserve(w,policy.hunting_workers.ids[i]);
    cooperative_hunting::commit(w,research,sites,reserve,farms,wild,ecology,policy.hunting_workers,sanctuary);
    for(unsigned i=0;i<policy.seasonal_workers.size();++i){
        const auto id=policy.seasonal_workers[i];
        projects.reserve(w,id);
        const auto at=live_slot(w,id);
        if(at>=2&&at<live_capacity)(void)seasonal_observation::work(w,research,sites,reserve,w.descendants[at-2],i,sanctuary);
    }
#endif
    #ifdef PG_GARDEN_SANCTUARY_PROBE
    re=discovery::advance(w,research,cadence,sanctuary);
#else
    re=discovery::advance(w,research,cadence);
#endif
    research.excluded_worker=0;
#ifdef PG_LAB_SPARSE_RESEARCH_EXPERIMENT
    if(research.research_storage_fault)return false;
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    ce=construction::advance(w,research,sites);
#else
    if(re.kind==discovery::EventKind::none) ce=construction::advance(w,research,sites);
    else construction::discard_pending(sites);
#endif
#else
    if(building) ce=construction::advance(w,research,sites);
    else {
        const bool researching=research_paused_now();
        #ifdef PG_GARDEN_SANCTUARY_PROBE
    re=discovery::advance(w,research,cadence,sanctuary);
#else
    re=discovery::advance(w,research,cadence);
#endif
        if(!researching&&!research_paused_now()&&re.kind==discovery::EventKind::none)
            ce=construction::advance(w,research,sites);
        else construction::discard_pending(sites);
    }
#endif
    phase_profile::mark(Phase::economy);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    for(unsigned store_index=0;store_index<construction::store_count;++store_index){
        const auto& claims=policy.store_workers[store_index];
        if(!claims.count)continue;
        const auto store_slot=construction::store_slot(store_index);
        auto& store_stock=storage::local_state(reserve,store_index);
        auto& storekeeper=multi_field::store_position(farms,store_index);
#else
    if(!busy&&!research_paused_now()&&construction::active(sites)<0&&
       re.kind==discovery::EventKind::none&&ce.kind==construction::EventKind::none) {
#endif
#ifdef PG_D1000_RESEARCH_PROBE
        const auto deposit=[&](Citizen& worker) noexcept {
            if(discovery::is_researcher(research,worker.id))return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            // Do not steal another worker's already reserved action.
            if(policy.herd_workers.contains(worker.id)||policy.material_workers.contains(worker.id)||
               policy.clothing_workers.contains(worker.id)||policy.cordage_workers.contains(worker.id)||
               policy.handoff_workers.contains(worker.id)
#ifdef PG_MANURE_PROBE
               ||policy.soil_reserved(worker.id)
#endif
               )return false;
            for(auto id:policy.field_workers)if(id==worker.id)return false;
#endif
#ifdef PG_LAB_FARM_POSITION_EXPERIMENT
            constexpr auto role=career::registry::Role::storekeeper;
            constexpr auto index=unsigned(role)-career::work_time::first_role;
            const auto before=worker.career_time.ticks[index];
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            if(!storage::deposit_at(w,sites.sites[store_slot],sites.sites[construction::campfire],
                                    store_stock,worker,&research))return false;
#else
            if(!storage::deposit(w,sites,reserve,worker,&research))return false;
#endif
#ifdef PG_LAB_FARM_POSITION_EXPERIMENT
            // Drying is role 8 and cannot claim a role-7 position.
            if(worker.career_time.ticks[index]>before&&!multi_field::has_primary(farms,worker.id))
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                (void)workplace_responsibility::appoint(w,research,sites,storekeeper,store_slot,role,worker,1);
#else
                (void)workplace_responsibility::appoint(w,research,sites,farms.storekeeper,
                    construction::store,role,worker,1);
#endif
#endif
            return true;
        };
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        // Reuse the existing deposit transaction: every helper rechecks
        // real surplus, current reserve demand and the age-aware lot ledger.
        // Actual incumbent first; otherwise best experienced vacant-position
        // candidate. Never claim experience for rejected or surplus helpers.
        const auto candidate=[&](unsigned i) noexcept -> Citizen* {
            const auto slot=live_slot(w,claims.actors[i]);
            if(slot<2||slot>=live_capacity)return nullptr;
            auto& worker=w.descendants[slot-2];
            return storage::can_deposit_at(w,sites.sites[store_slot],store_stock,worker)&&
                discovery::actor_knows(research,worker,discovery::food_storage)?&worker:nullptr;
        };
        unsigned preferred=claims.count;
        auto best_rank=career::Rank::apprentice;
        for(unsigned i=0;i<claims.count;++i){
            auto* worker=candidate(i);
            if(!worker)continue;
            if(worker->id==storekeeper.manager){preferred=i;break;}
            if(storekeeper.manager||multi_field::has_primary(farms,worker->id)||
               !workplace_responsibility::qualified(w,research,*worker,career::registry::Role::storekeeper))continue;
            const auto rank=workplace_responsibility::experience_rank(*worker,career::registry::Role::storekeeper);
            if(preferred==claims.count||rank>best_rank){preferred=i;best_rank=rank;}
        }
        if(preferred<claims.count)
            if(auto* worker=candidate(preferred))(void)deposit(*worker);
        for(unsigned i=0;i<claims.count;++i){
            if(i==preferred)continue;
            if(auto* worker=candidate(i))(void)deposit(*worker);
        }
#else
#ifdef PG_LAB_FARM_POSITION_EXPERIMENT
        bool filled=false;
        if(farms.storekeeper.manager){
            const auto slot=live_slot(w,farms.storekeeper.manager);
            if(slot>=2&&slot<live_capacity)filled=deposit(w.descendants[slot-2]);
        }
        // Only a vacant workplace can prefer experienced applicants.
        // Existing incumbent priority and qualified helper fallback remain.
        if(!filled&&!farms.storekeeper.manager&&sites.sites[construction::store].stage==construction::Stage::complete){
            Citizen* best=nullptr;auto best_rank=career::Rank::apprentice;
            for(std::size_t i=0;i<w.descendant_count;++i){
                auto& worker=w.descendants[i];
                if(discovery::is_researcher(research,worker.id)||
                   !storage::can_deposit(w,sites,reserve,worker)||
                   !workplace_responsibility::qualified(w,research,worker,career::registry::Role::storekeeper))continue;
                const auto rank=workplace_responsibility::experience_rank(worker,career::registry::Role::storekeeper);
                if(rank>best_rank){best=&worker;best_rank=rank;}
            }
            if(best)filled=deposit(*best);
        }
        if(!filled)
#endif
        for(std::size_t i=0;i<w.descendant_count;++i)
            if(deposit(w.descendants[i]))break;
#endif
#else
        for(auto& founder:w.founders) if(storage::deposit(w,sites,reserve,founder,&research)) break;
#endif
    }
    storage::spoil(w.tick,reserve);
#ifdef PG_RESERVE_GOAL_PROBE
    storage::refresh_goal(w,sites,reserve);
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    for(unsigned field=0;field<construction::field_count;++field){
        if(!policy.field_workers[field])continue;
        const auto before=farms.crops[field].food;
        const auto slot=live_slot(w,policy.field_workers[field]);
#else
    if(policy.chosen&&!busy&&!research_paused_now()&&construction::active(sites)<0&&
       re.kind==discovery::EventKind::none&&ce.kind==construction::EventKind::none&&
       deposits==reserve.deposited) {
        const auto field=policy.selected;
        const auto before=farms.crops[field].food;
        const auto slot=live_slot(w,policy.chosen);
#endif
        if(slot<live_capacity) {
            auto& worker=slot<2?w.founders[slot]:w.descendants[slot-2];
 #ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            if(discovery::is_researcher(research,worker.id))continue;
            const auto proposed=agriculture::task(w,sites,farms.crops[field],w.tick,
                construction::field_slot(field));
            // Reserve meals and deposits may have changed coverage since
            // selection. Recheck new recruitment before any paid debit.
            if(!multi_field::has_primary(farms,worker.id)&&
               agriculture::role_for_task(proposed)==career::registry::Role::farmer&&
               food_council::vacancy_demand(w,sites,reserve,farms,field).stocked)continue;
            // Each independent council may coordinate one real paid field
            // action per tick. The existing barter limit remains unchanged.
            const auto owner=food_council::owner(farms,field);
            auto* council=owner<construction::store_count?&food_council::at(farms,owner):nullptr;
            const bool coordinated=policy.field_council[field]&&council&&council->last_tick<w.tick&&
                food_council::matches(*council,
                    food_council::jurisdictions(w,research,sites,farms,sanctuary)[owner])&&
                food_council::priority(w,sites,reserve,farms,worker,field,proposed);
            if(coordinated&&council->coordinated==UINT64_MAX)return false;
#endif
 #ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            food_barter::Receipt offer{};
            if(proposed==agriculture::Task::distribute&&farms.market.last_tick<w.tick){
                const auto field_slot=construction::field_slot(field);
                const auto dest=farm_distribution::destination(w,sites,sites.sites[field_slot].tile);
                if(dest>=0)for(unsigned i=0;i<construction::store_count;++i){
                    const auto slot=construction::store_slot(i);
                    const auto& site=sites.sites[slot];
                    if(site.stage!=construction::Stage::complete||site.tile!=unsigned(dest))continue;
                    const auto authority=food_council::trade_authority(
                        w,research,sites,farms,field,i,sanctuary);
                    // An ordinary individual exchange is not a diplomatic
                    // treaty. Established opposing councils must both authorize.
                    if(owner<construction::store_count&&owner!=i&&
                       food_council::at(farms,i).formed&&!authority.source)break;
                    offer=food_barter::plan(w,research,sites,worker,field_slot,
                        farms.roles[field].manager,multi_field::store_position(farms,i).manager,
                        sanctuary,slot,authority);
                    break;
                }
            }
#endif
            const auto action=agriculture::work(w,research,sites,farms.crops[field],worker,
               construction::field_slot(field)
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
               ,&farms.market,offer
#endif
               );
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            if(coordinated&&action!=agriculture::Task::none&&
               (action!=proposed||!food_council::record(*council,w.tick,worker.id,field,action)))return false;
#endif
            if(action==agriculture::Task::harvest)p.food+=farms.crops[field].food-before;
#ifdef PG_LAB_FARM_POSITION_EXPERIMENT
            if(!multi_field::has_primary(farms,worker.id))
                (void)farm_responsibility::appoint(w,research,sites,farms.roles,field,worker,action);
#endif
        }
    }
    irrigation::transfer(w,sites,water);
    for(unsigned field=0;field<construction::field_count;++field)
        agriculture::recover_soil(w,sites,farms.crops[field],construction::field_slot(field));
    mark_development(w,sites,wild);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    for(unsigned i=0;i<policy.herd_workers.count;++i){
        const auto& claim=policy.herd_workers.entries[i];
        const auto slot=live_slot(w,claim.actor);
        if(slot<2||slot>=live_capacity||construction::location(w.descendants[slot-2])!=claim.tile)continue;
        auto& handler=w.descendants[slot-2];
#else
    if(policy.handler&&!busy&&!research_paused_now()&&construction::active(sites)<0&&
       re.kind==discovery::EventKind::none&&ce.kind==construction::EventKind::none&&
       !policy.chosen&&deposits==reserve.deposited)
        if(const auto slot=live_slot(w,policy.handler);slot<live_capacity) {
            auto& handler=slot<2?w.founders[slot]:w.descendants[slot-2];
#endif
            const auto completed=
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                discovery::is_researcher(research,handler.id)?Task::none:
#endif
                work(w,research,sites,wild,animals,handler,true
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                    ,policy.herd_pen[i]
#endif
                );
#ifdef PG_LAB_FARM_POSITION_EXPERIMENT
            if(completed!=Task::none&&!multi_field::has_primary(farms,handler.id))
                (void)workplace_responsibility::appoint(w,research,sites,
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                    multi_field::herder_position(farms,policy.herd_pen[i]),
                    construction::enclosure_slot(policy.herd_pen[i]),
#else
                    farms.herder,construction::enclosure,
#endif
                    career::registry::Role::livestock_handler,handler,1);
#else
            (void)completed;
#endif
        }
#ifdef PG_MANURE_PROBE
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    for(unsigned i=0;i<policy.soil_count&&work_accident::available();++i){
        const auto& claim=policy.soil_workers[i];
        const auto slot=live_slot(w,claim.actor);
        if(slot>=2&&slot<live_capacity)
            (void)manure::paid::commit(w,research,sites,farms,animals.organic,w.descendants[slot-2],claim.task);
    }
#else
    if(policy.soil_worker&&!busy&&!research_paused_now()&&construction::active(sites)<0&&
       re.kind==discovery::EventKind::none&&ce.kind==construction::EventKind::none&&
       !policy.handler&&!policy.chosen&&deposits==reserve.deposited)
        if(const auto slot=live_slot(w,policy.soil_worker);slot<live_capacity) {
            auto& worker=slot<2?w.founders[slot]:w.descendants[slot-2];
            manure::work(w,research,sites,farms,animals.organic,worker,policy.soil_task);
        }
#endif
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // The clock has advanced and ordinary mortality is complete. Expire
    // stock before admitting any material conversion for this tick.
    hides::expire(wild.raw_hides,w.tick);
    if(wild.raw_hides.fault)return false;
    // Retain deterministic category order; workers within each category
    // follow stable reservation order. Re-resolve IDs after ordinary deaths.
    material_demand::Index current_material_demand{};
    for(unsigned i=0;i<policy.material_workers.count&&work_accident::available();++i){
        const auto& claim=policy.material_workers.entries[i];
        const auto slot=live_slot(w,claim.actor);
        if(slot>=2&&slot<live_capacity&&construction::location(w.descendants[slot-2])==claim.tile)
            (void)hides::runtime::commit(wild.raw_hides,w,research,w.descendants[slot-2],sanctuary,current_material_demand);
    }
    for(unsigned i=0;i<policy.clothing_workers.count&&work_accident::available();++i){
        const auto& claim=policy.clothing_workers.entries[i];
        const auto slot=live_slot(w,claim.actor);
        if(slot>=2&&slot<live_capacity&&construction::location(w.descendants[slot-2])==claim.tile)
            (void)clothing::runtime::commit(wild.raw_hides,w,research,w.descendants[slot-2],sanctuary,claim.recipient,
                multi_field::material_market(w,research,sites,farms,w.descendants[slot-2]));
    }
    for(unsigned i=0;i<policy.cordage_workers.count&&work_accident::available();++i){
        const auto& claim=policy.cordage_workers.entries[i];
        const auto slot=live_slot(w,claim.actor);
        if(slot>=2&&slot<live_capacity&&construction::location(w.descendants[slot-2])==claim.tile)
            (void)cordage::runtime::commit(wild,w,research,w.descendants[slot-2],sanctuary,current_material_demand);
    }
    for(unsigned i=0;i<policy.handoff_workers.count&&work_accident::available();++i){
        const auto& claim=policy.handoff_workers.entries[i];
        const auto slot=live_slot(w,claim.actor);
        if(slot>=2&&slot<live_capacity&&construction::location(w.descendants[slot-2])==claim.tile)
            (void)material_handoff::commit(wild.raw_hides,w,research,w.descendants[slot-2],sanctuary);
    }
    // Procure only after civilian material work and before the shared
    // occupational hazard owner closes this tick's paid-action receipts.
    if(military_gear&&residences&&upkeep){
        (void)military::service_reconciliation::advance(w,sites,*military_gear,wild.raw_hides);
        (void)military::mandate::advance(w,research,sites,farms,*residences,sanctuary);
        military::production::Receipt produced{};
        (void)military::production::advance(w,research,sites,farms,*residences,upkeep->roles,
            wild.raw_hides,*military_gear,sanctuary,produced);
        (void)military::supply::advance(w,research,sites,farms,*residences,upkeep->roles,
            *military_gear,sanctuary);
        (void)military::replacement::advance(w,research,sites,farms,*residences,
            *military_gear,wild.raw_hides,sanctuary);
        military::admission::Decision admitted{};
        (void)military::admission::advance(w,research,sites,farms,*residences,upkeep->roles,
            *military_gear,wild.raw_hides,sanctuary,admitted);
        military::command::reconcile(w,*military_gear,research,sites,farms,*residences,sanctuary);
        (void)military::guard::schedule(w,*military_gear,research,sites,farms,
            *residences,sanctuary);
    }
#endif
#ifdef PG_LAB_WORK_ACCIDENT_EXPERIMENT
    bool fatality=false;
    if(!work_accident::finish(w,accident_exposures.pending(),sanctuary,fatality
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
        ,injury::runtime::Admit{*wounds}
#endif
        ))return false;
    if(fatality){
        discovery::reconcile_holders(w,research);
        discovery::mirror_experiment(research);
    }
#endif
#ifdef PG_LAB_CONFLICT_RUNTIME_EXPERIMENT
    bool conflict_fatality=false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    const auto political_context=residences?
        polity_hostility::capture(w,research,sites,farms,*residences,sanctuary):
        polity_hostility::Context{};
#endif
    if(!local_conflict::runtime::finish(w,sanctuary,conflict_fatality
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
        ,injury::runtime::Admit{*wounds}
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        ,local_conflict::runtime::SupplyView{&sites,&reserve}
#endif
        ))return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(political_context.tick&&local_conflict::runtime::active)
        polity_hostility::consume_completed(farms.hostility,political_context,
            local_conflict::runtime::active->phase());
#endif
    if(conflict_fatality){
        discovery::reconcile_holders(w,research);
        discovery::mirror_experiment(research);
    }
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(research.research_storage_fault)return false;
#endif
    phase_profile::mark(Phase::animal_ecology);
    pulse(w,sites,animals,wildlife::sustainable_candidate,true);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(animals.organic.pollution_fault)return false;
#endif
    wildlife::advance(w,wild,ecology,wildlife::predator_candidate,false
#ifdef PG_HABITAT_ECOLOGY_PROBE
                      ,habitat_for(renewal)
#endif
                      );
    crop_loss::evaluate_fields(w,sites,farms);
    if(fish) freshwater::pulse(w,*fish,fish_balance,network);
#ifdef PG_LAB_RAW_HIDE_EXPERIMENT
    hides::expire(wild.raw_hides,w.tick);
    if(wild.raw_hides.fault)return false;
#endif
    return true;
}
inline bool step(World& w,discovery::State& research,construction::State& sites,
                 storage::State& reserve,cooking::State& cooked,shelter::State& sheltered,
                 settlement::State& home,multi_field::State& farms,irrigation::State& water,
                 wildlife::Wildlife& wild,wildlife::Totals& ecology,State& animals,
                 Production& p,discovery::Event& re,construction::Event& ce,std::uint64_t cadence) noexcept {
    return step_with_renewal(w,research,sites,reserve,cooked,sheltered,home,farms,water,
                            wild,ecology,animals,p,re,ce,cadence,agriculture::Renewal{sites});
}
}
