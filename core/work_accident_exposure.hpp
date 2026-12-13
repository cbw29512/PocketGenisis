#pragma once
#if !defined(PG_LAB_SHARED_HAZARD_EXPERIMENT) || !defined(PG_LAB_CAREER_TIME_EXPERIMENT)
#error "Work accident pilot requires shared hazard schema and actual paid work"
#endif
#include "world.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include <vector>
#include <algorithm>
#endif

namespace genesis::work_accident {
// Existing integrated discretionary project owners admit at most one paid
// action per tick. Refuse additional actions until multi-worker scheduling
// is explicitly qualified. No new persistent citizen field is necessary.
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline constexpr unsigned version=4;
#else
inline constexpr unsigned version=2;
#endif
struct Exposure {std::uint64_t tick{},actor{};unsigned role{},x{},y{};};
struct Pending {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    std::vector<Exposure> work;
#else
    Exposure work{};
#endif
    bool fault{};
};
inline Pending* active=nullptr;
class Capture {
    Pending pending_{};
    Pending* previous_{active};
public:
    Capture() noexcept {active=&pending_;}
    Capture(const Capture&)=delete;
    Capture& operator=(const Capture&)=delete;
    ~Capture(){active=previous_;}
    const Pending& pending() const noexcept {return pending_;}
};
inline bool available() noexcept {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    return active&&!active->fault&&active->work.size()<descendant_capacity;
#else
    return active&&!active->fault&&!active->work.actor;
#endif
}
// Preflight allocation before any resource debit.
inline bool prepare(unsigned count=1) noexcept {
    if(!count||!available())return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    auto& work=active->work;
    if(count>descendant_capacity-work.size())return false;
    if(work.size()+count>work.capacity()){
        try{work.reserve(std::min<std::size_t>(descendant_capacity,
                       std::max<std::size_t>(work.size()+count,std::max<std::size_t>(8,work.capacity()*2))));}
        catch(...){active->fault=true;return false;}
    }
#else
    if(count!=1)return false;
#endif
    return true;
}
inline void record(const Citizen& worker,std::uint64_t tick,unsigned role) noexcept {
    if(!active)return;
    if(!available()||worker.id<3||!career::work_time::tracked(role)||!tick){
        active->fault=true;return;
    }
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(active->work.size()==active->work.capacity()){active->fault=true;return;}
    active->work.push_back({tick,worker.id,role,worker.x,worker.y});
#else
    active->work={tick,worker.id,role,worker.x,worker.y};
#endif
}
}
