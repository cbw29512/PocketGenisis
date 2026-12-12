#pragma once
#if !defined(PG_WILDLIFE_AGE_PROBE) || !defined(PG_WILDLIFE_CONDITION_PROBE) || !defined(PG_ROOTED_FORAGE_PROBE) || !defined(PG_WILDLIFE_ENCOUNTER_PROBE) || !defined(PG_WILDLIFE_ACCESS_PROBE) || !defined(PG_WILDLIFE_CAUSE_EVIDENCE) || defined(PG_ADVANCED_GEOLOGY_LAB_PROBE)
#error "Ecology codec requires the current full laboratory layout"
#endif
#include "../core/terrain_renewal.hpp"
#include "byte_codec.hpp"

namespace genesis::storage::lab_ecology {
// Owned scratch component, not a second running world. The field visitor
// also accepts integrated::State, so encoding never copies the live maps.
struct Snapshot {
    terrain_probe::State terrain{};
    terrain_resources::State minerals{};
    hydrology::State drainage{};
    wildlife::Wildlife wild{};
    freshwater::State fish{};
    wildlife::Totals ecology{};
    std::uint64_t initial_wild{};
};
template<class IO,class T> inline void totals_fields(IO& io,T& t){
    io.field(t.hunt_attempts);io.field(t.hunt_successes);
    io.field(t.hunt_energy);io.field(t.hunt_unused);
    io.field(t.births);io.field(t.deaths);io.field(t.hunted);io.field(t.meals);
    io.field(t.food);io.field(t.water);io.field(t.predation);io.field(t.spoiled);
    io.field(t.migrated);io.field(t.displaced_deaths);io.field(t.meat_created);
    io.field(t.forage_eaten);io.field(t.water_excursion);
    for(auto& c:t.by_species){
        io.field(c.births);io.field(c.predation);io.field(c.hunted);
        io.field(c.displaced);io.field(c.food);io.field(c.water);
        io.field(c.both);io.field(c.unclassified);
    }
}
template<class IO,class S> inline void fields(IO& io,S& s){
    for(auto& c:s.terrain.cells){io.field(c.elevation);io.field(c.moisture);io.field(c.biome);}
    for(auto& d:s.minerals.deposits){io.field(d.remaining);io.field(d.kind);io.field(d.discovered);
#ifdef PG_LAB_PLANET_ENDOWMENT_EXPERIMENT
        io.field(d.survey_progress);io.field(d.mined_total);io.field(d.mine_progress);io.field(d.ore_bin);io.field(d.mine_tool);
        io.field(d.store_tile);io.field(d.store_progress);io.field(d.stored_ore);
#endif
    }
    for(auto& c:s.drainage.cells){io.field(c.downstream);io.field(c.area);io.field(c.runoff);}
    for(auto& t:s.wild.tiles){
        for(auto& n:t.count)io.field(n);
        io.field(t.meat);
        for(auto& n:t.young)io.field(n);
        for(auto& n:t.older_young)io.field(n);
        for(auto& n:t.food_reserve)io.field(n);
        for(auto& n:t.water_reserve)io.field(n);
        io.field(t.forage_stock);
    }
    for(auto& n:s.wild.developed)io.field(n);
#ifdef PG_LAB_RAW_HIDE_EXPERIMENT
    auto& hides=s.wild.raw_hides;
    for(auto& lot:hides.lots){io.field(lot.expires);io.field(lot.tile);io.field(lot.units);}
    io.field(hides.count);io.field(hides.produced);io.field(hides.spoiled);
    io.field(hides.discarded);io.field(hides.fault);
    for(auto& lot:hides.prepared){io.field(lot.tile);io.field(lot.units);}
    io.field(hides.prepared_count);io.field(hides.converted);io.field(hides.water_used);
    io.field(hides.stone_used);io.field(hides.work_used);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    for(auto& lot:hides.bindings.lots){io.field(lot.tile);io.field(lot.units);}
    io.field(hides.bindings.count);io.field(hides.bindings.produced);io.field(hides.bindings.consumed);
    io.field(hides.garments_made);io.field(hides.equipment_made);io.field(hides.military_practice_uses);
    for(auto& remaining:hides.tools.remaining)io.field(remaining);
    for(auto& custodian:hides.tools.custodian)io.field(custodian);
    io.field(hides.tools.active_custodies);
    io.field(hides.tools.crafted);io.field(hides.tools.used);
    io.field(hides.tools.repairs);io.field(hides.tools.restored);
#endif
#endif
    io.field(s.wild.forage_grown);io.field(s.wild.forage_cleared);
    for(auto& c:s.fish.cells){io.field(c.habitat);io.field(c.fish);io.field(c.forage);}
    auto& f=s.fish;
    io.field(f.initial);io.field(f.births);io.field(f.deaths);io.field(f.caught);
    io.field(f.forage_initial);io.field(f.forage_grown);io.field(f.forage_eaten);
    io.field(f.last_pulse);io.field(f.water_deaths);io.field(f.food_deaths);io.field(f.migrated);
    totals_fields(io,s.ecology);io.field(s.initial_wild);
}
}
