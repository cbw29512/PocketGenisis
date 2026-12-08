#pragma once
#if !defined(PG_LAB_SHARED_HAZARD_EXPERIMENT) || !defined(PG_LAB_CAREER_TIME_EXPERIMENT)
#error "Work accident pilot requires shared hazard schema and actual paid work"
#endif
#include "world.hpp"

namespace genesis::work_accident {
// Existing integrated discretionary project owners admit at most one paid
// action per tick. Refuse additional actions until multi-worker scheduling
// is explicitly qualified. No new persistent citizen field is necessary.
inline constexpr unsigned version=2;
struct Exposure {std::uint64_t tick{},actor{};unsigned role{},x{},y{};};
struct Pending {Exposure work{};bool fault{};};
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
inline bool available() noexcept {return active&&!active->fault&&!active->work.actor;}
inline void record(const Citizen& worker,std::uint64_t tick,unsigned role) noexcept {
    if(!active)return;
    if(!available()||worker.id<3||!career::work_time::tracked(role)||!tick){
        active->fault=true;return;
    }
    active->work={tick,worker.id,role,worker.x,worker.y};
}
}
