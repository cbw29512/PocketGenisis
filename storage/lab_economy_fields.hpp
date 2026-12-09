#pragma once
// Initialize the authoritative integrated layout before validating its feature flags.
#include "../core/integrated_world.hpp"
#if !defined(PG_D1000_RESEARCH_PROBE) || !defined(PG_MORTAL_FARMING_PROBE) || \
    !defined(PG_FARM_SEED_SUPPLY_PROBE) || !defined(PG_CROP_LOSS_PROBE) || \
    !defined(PG_LIVESTOCK_PROBE) || !defined(PG_MANURE_PROBE) || \
    !defined(PG_SOIL_FERTILITY_PROBE)
#error "Laboratory economy persistence requires the complete full-engine economy profile"
#endif
#include "lab_ecology_fields.hpp"

namespace genesis::storage::lab_economy {
inline void flag(Writer& io,bool value){io.field(static_cast<std::uint8_t>(value));}
inline void flag(Reader& io,bool& value){
    std::uint8_t encoded{};io.field(encoded);
    if(encoded>1)throw std::runtime_error("invalid economy boolean");
    value=encoded!=0;
}
inline void tile_index(Writer& io,const std::size_t& value){
    if(value>std::size_t(width)*height)throw std::runtime_error("economy tile index out of range");
    io.field(static_cast<std::uint16_t>(value));
}
inline void tile_index(Reader& io,std::size_t& value){
    std::uint16_t encoded{};io.field(encoded);
    if(encoded>std::size_t(width)*height)throw std::runtime_error("economy tile index out of range");
    value=encoded;
}
struct Context {std::uint64_t seed{},tick{},cadence{};};
struct Snapshot {
    Context context{};
    multi_field::State farms{};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    military::equipment::Stock military_stock{};
    military::strategic::Book strategic_decisions{};
    military::deployment::Book deployments{};
    military::consequences::Book war_effects{};
#endif
    irrigation::State water{};
    livestock::State animals{};
    world_admission::Selection founding{};
    std::uint64_t cadence{};
    world_step::Rules laws{};
};
template<class IO,class Crop> inline void agriculture_fields(IO& io,Crop& c){
    io.field(c.stage);
    io.field(c.mortal_tasks);io.field(c.observed_lessons);
    io.field(c.last_work);io.field(c.plants);io.field(c.tended);io.field(c.water);
    io.field(c.harvests);io.field(c.food);io.field(c.seed_delivered);
    io.field(c.nutrients.fertility);io.field(c.nutrients.spent);
    io.field(c.nutrients.restored);io.field(c.nutrients.last_recovery);
    io.field(c.nutrients.amended);
    io.field(c.drought_losses);io.field(c.spoilage_losses);
    io.field(c.lost_water);io.field(c.dry_since);io.field(c.distributed);
}
template<class IO,class S> inline void selection_fields(IO& io,S& s){
    auto& selection=s.founding;
    io.field(selection.requested_seed);io.field(selection.accepted_seed);
    io.field(selection.attempts);flag(io,selection.accepted);
    auto& report=selection.report;
    for(auto& n:report.biomes)io.field(n);
    for(auto& n:report.ore)io.field(n);
    for(auto& n:report.groups)io.field(n);
    for(auto& n:report.water_regions)io.field(n);
    for(auto& n:report.fish_regions)io.field(n);
    io.field(report.fish_tiles);io.field(report.founder_pairs);io.field(report.wet_sinks);
    tile_index(io,report.spawn_a);
    tile_index(io,report.spawn_b);
    flag(io,report.valid_data);flag(io,report.accepted);
}
template<class IO,class S> inline void fields(IO& io,S& s){
    for(auto& crop:s.farms.crops)agriculture_fields(io,crop);
#ifdef PG_LAB_FARM_POSITION_EXPERIMENT
    const auto position=[&](auto& role){
        io.field(role.manager);io.field(role.since);io.field(role.last_near);
        io.field(role.assignments);io.field(role.vacancies);io.field(role.review.last_age);
    };
    for(auto& role:s.farms.roles)position(role);
    position(s.farms.storekeeper);position(s.farms.herder);
    for(auto& role:s.farms.extra_storekeepers)position(role);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    for(auto& role:s.farms.extra_herders)position(role);
    for(unsigned i=0;i<construction::store_count;++i){
        auto& council=food_council::at(s.farms,i);
        io.field(council.chair);io.field(council.since);io.field(council.formed);io.field(council.ended);
        io.field(council.coordinated);io.field(council.last_tick);io.field(council.last_actor);
        io.field(council.last_chair);io.field(council.last_field);io.field(council.last_task);
        io.field(council.store);io.field(council.fields);io.field(council.last_store);
        auto& mandate=council.military;
        io.field(mandate.organization);io.field(mandate.chair);io.field(mandate.term);
        io.field(mandate.serial);io.field(mandate.decided);io.field(mandate.revoked);
        io.field(mandate.fields);io.field(mandate.winning_faces);io.field(mandate.roll);
    }
    auto& market=s.farms.market;
    io.field(market.exchanges);io.field(market.units);io.field(market.last_tick);
    io.field(market.negotiated);io.field(market.negotiated_units);io.field(market.last_negotiated);
    io.field(market.last_authority.source);io.field(market.last_authority.destination);
    io.field(market.last_authority.source_chair);io.field(market.last_authority.destination_chair);
    io.field(market.last_authority.source_slot);io.field(market.last_authority.destination_slot);
    io.field(market.last_authority.field_slot);
    for(auto& pair:market.relations){
        io.field(pair.first);io.field(pair.second);io.field(pair.exchanges);
        io.field(pair.units);io.field(pair.last_tick);
        io.field(pair.first_chair);io.field(pair.second_chair);
    }
    for(auto& window:s.farms.support_windows){
        io.field(window.site);io.field(window.manager);io.field(window.since);io.field(window.withdrawn_at_start);
    }
#endif
#endif
    io.field(s.water.last_transfer);io.field(s.water.transfers);io.field(s.water.water);
    for(unsigned i=0;i<construction::enclosure_count;++i){
    auto& local=livestock::local_state(s.animals,i);
    for(auto& group:local.groups){
        io.field(group.count);io.field(group.captured);io.field(group.births);
        io.field(group.deaths);io.field(group.harvested);
    }
    lab_ecology::totals_fields(io,local.resources);
    io.field(local.meat_produced);io.field(local.last_pulse);
    io.field(local.supplied_food);io.field(local.supplied_water);
    io.field(local.fodder.balance);io.field(local.fodder.deposited);
    io.field(local.fodder.released);
    }
    io.field(s.animals.organic.balance);
    for(auto& carried:s.animals.organic.carried)io.field(carried);
    io.field(s.animals.organic.mortal_carried);io.field(s.animals.organic.carrier);
    io.field(s.animals.organic.feed);io.field(s.animals.organic.produced);
    io.field(s.animals.organic.applied);io.field(s.animals.organic.lost);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    for(auto& n:s.animals.organic.extra_balance)io.field(n);
    for(auto& n:s.animals.organic.extra_feed)io.field(n);
    io.field(s.animals.organic.cargoes.count);
    for(auto& load:s.animals.organic.cargoes.loads){io.field(load.actor);io.field(load.units);}
    io.field(s.animals.organic.pollution.recovered);
    for(auto& n:s.animals.organic.pollution.burden)io.field(n);
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    auto& stock=s.military_stock;
    io.field(stock.count);io.field(stock.produced);io.field(stock.retired);
    io.field(stock.retired_protective);
    auto& trial=stock.last_protective;
    io.field(trial.tick);io.field(trial.actor);io.field(trial.organization);
    io.field(trial.winning_faces);io.field(trial.roll);io.field(trial.loss_roll);
    auto& totals=stock.protective_trials;
    io.field(totals.attempts);io.field(totals.successes);io.field(totals.effective_ppm);
    for(auto& count:totals.failures_by_face)io.field(count);
    std::size_t attempts=stock.protective_history.size();
    io.count(attempts,military::production::limit);
    if constexpr(std::is_same_v<IO,Reader>)stock.protective_history.resize(attempts);
    for(auto& r:stock.protective_history){
        auto& t=r.trial;
        io.field(t.tick);io.field(t.actor);io.field(t.organization);
        io.field(t.winning_faces);io.field(t.roll);io.field(t.loss_roll);
        io.field(r.community);io.field(r.asset);io.field(r.paid_before);io.field(r.paid_after);
        io.field(r.tile);io.field(r.condition);io.field(r.planned_a);io.field(r.planned_b);
        io.field(r.before_a);io.field(r.before_b);io.field(r.after_a);io.field(r.after_b);
        io.field(r.tool_before);io.field(r.tool_after);
        for(auto& n:r.loss)io.field(n);
    }
    if(stock.count>military::equipment::capacity)
        throw std::runtime_error("invalid military equipment stock count");
    for(unsigned i=0;i<stock.count;++i){
        auto& a=stock.assets[i];
        io.field(a.id);io.field(a.organization);io.field(a.producer);io.field(a.completed);
        io.field(a.tile);io.field(a.condition);io.field(a.initial_condition);
        io.field(a.kind);io.field(a.holder);io.field(a.assigned);
    }
    auto& decisions=s.strategic_decisions;
    io.field(decisions.decisions);
    auto decision_fields=[&](auto& d){
        io.field(d.tick);io.field(d.id);io.field(d.initiator);io.field(d.defender);
        io.field(d.chair);io.field(d.term);io.field(d.serial);io.field(d.faces);io.field(d.roll);
        auto force=[&](auto& f){
            io.field(f.ready);io.field(f.condition);io.field(f.protection);io.field(f.food);io.field(f.water);
        };
        force(d.attacking);force(d.defending);
    };
    for(auto& d:decisions.latest)decision_fields(d);
    std::size_t history_size=decisions.history.size();
    io.count(history_size,military::strategic::history_limit);
    if constexpr(std::is_same_v<IO,Reader>)decisions.history.resize(history_size);
    for(auto& entry:decisions.history){
        io.field(entry.pair);decision_fields(entry.decision);
    }
    std::size_t peace_size=decisions.peace.size();
    io.count(peace_size,military::strategic::history_limit);
    if constexpr(std::is_same_v<IO,Reader>)decisions.peace.resize(peace_size);
    for(auto& p:decisions.peace){
        io.field(p.decision);io.field(p.tick);io.field(p.duration);io.field(p.until);
        auto consent=[&](auto& c){
            io.field(c.chair);io.field(c.term);io.field(c.serial);io.field(c.faces);io.field(c.roll);
        };
        consent(p.a);consent(p.b);
    }
    auto& deployment=s.deployments;
    std::size_t records=deployment.records.size(),members=deployment.members.size();
    io.count(records,military::deployment::limit);io.count(members,military::deployment::limit);
    if constexpr(std::is_same_v<IO,Reader>){
        deployment.records.resize(records);deployment.members.resize(members);
    }
    for(auto& d:deployment.records){
        io.field(d.decision);io.field(d.tick);io.field(d.winner);
        io.field(d.strength_a);io.field(d.strength_b);io.field(d.offset);io.field(d.count);
        io.field(d.roll_a);io.field(d.roll_b);io.field(d.tie);
        io.field(d.policy.person);io.field(d.policy.condition);io.field(d.policy.wear);
        io.field(d.policy.physical);io.field(d.policy.training);io.field(d.policy.training_cap);
        io.field(d.policy.protective_wear);
    }
    for(auto& m:deployment.members){
        io.field(m.actor);io.field(m.organization);io.field(m.asset);io.field(m.before);
        io.field(m.after);io.field(m.grade);io.field(m.food);io.field(m.water);
        io.field(m.duty_before);io.field(m.duty_after);
        io.field(m.food_until);io.field(m.water_burden);
        io.field(m.water_source_plus_one);io.field(m.tile);
        for(auto& n:m.immunity)io.field(n);
        for(auto& n:m.resistance)io.field(n);
        io.field(m.training);io.field(m.protection_asset);io.field(m.protection_before);
        io.field(m.protection_after);io.field(m.strength);io.field(m.endurance);
    }
    auto& effects=s.war_effects;
    std::size_t effect_records=effects.records.size(),effect_rows=effects.rows.size();
    io.count(effect_records,military::deployment::limit);
    io.count(effect_rows,military::deployment::limit);
    if constexpr(std::is_same_v<IO,Reader>){
        effects.records.resize(effect_records);effects.rows.resize(effect_rows);
    }
    for(auto& e:effects.records){
        io.field(e.decision);io.field(e.policy.winning_harm);io.field(e.policy.losing_harm);
        io.field(e.policy.departure);for(auto& n:e.policy.damage)io.field(n);
        for(auto& n:e.policy.impairment)io.field(n);
        io.field(e.policy.protection_bp);
    }
    for(auto& row:effects.rows){
        io.field(row.actor);io.field(row.roll);io.field(row.raw);
        io.field(row.before);io.field(row.after);io.field(row.effect);
        io.field(row.impairment_before);io.field(row.impairment_after);io.field(row.harm_faces);
    }
#endif
    selection_fields(io,s);
    io.field(s.cadence);
    io.field(s.laws.id);io.field(s.laws.mechanic_bits);io.field(s.laws.cadence);
}
}
