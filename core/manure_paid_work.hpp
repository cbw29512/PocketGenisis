#pragma once
#include "manure_work.hpp"
#include "career_role_registry.hpp"
#include "technology_effects.hpp"
namespace genesis::manure::paid {
inline constexpr unsigned version=2;
struct Stock {std::uint64_t stored{},carried{},burden{},recovered{},applied{},fertility{};};
struct Receipt {std::uint64_t tick{},actor{},community{};unsigned tile{},task{},level{};Stock before{},after{};};
using Sink=void(*)(void*,const Receipt&) noexcept;
inline Sink sink=nullptr;
inline void* context=nullptr;
inline Stock capture(const Store& s,const soil::State& n,unsigned tile,std::uint64_t actor,
                     int pen) noexcept {
    return {pen>=0?local_balance(s,unsigned(pen)):0u,cargo::held(s.cargoes,actor),s.pollution.burden[tile],s.pollution.recovered,s.applied,n.fertility};
}
// Reuse the existing transaction and paid farm logistics owner.
inline bool commit(World& w,const discovery::State& knowledge,const construction::State& sites,
        multi_field::State& farms,Store& s,Citizen& worker,Task task) noexcept {
    if(!w.tick||!qualified(w,knowledge,worker)||!valid_inventory(s))return false;
    const auto known=technology_effects::retained(knowledge,worker,discovery::soil_amendment);
    if(!known.community||!known.level)return false;
    const auto field=target_field(w,sites,farms,worker);
    if(field<0)return false;
    const auto tile=construction::location(worker);
    const auto& nutrients=farms.crops[unsigned(field)].nutrients;
    const auto pen=livestock::pen_at(w,sites,tile);
    const auto before=capture(s,nutrients,tile,worker.id,pen);
    return career::registry::admit_paid_task(career::registry::Role::farm_logistics,worker,w.tick,[&]() noexcept {
        if(!manure::work(w,knowledge,sites,farms,s,worker,task))return false;
        if(sink)sink(context,{w.tick,worker.id,known.community,tile,unsigned(task),known.level,before,capture(s,nutrients,tile,worker.id,pen)});
        return true;
    });
}
}
