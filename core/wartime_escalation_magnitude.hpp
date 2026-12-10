#pragma once
#include "annual_world_event.hpp"
#include "event_magnitude.hpp"

namespace genesis::military::wartime_magnitude {
// Abstract, deterministic opportunity only. The future strategic conflict
// owner must verify actual admission, capability and the once-per-world-year
// consumption record before using this result. No weapon or damage model.
inline constexpr unsigned version=1,world_faces=1000;
inline constexpr std::uint64_t domain=UINT64_C(0x5741524D41473131);
enum class Scope : std::uint8_t { invalid,none,fizzle,local,worldwide };
struct Result {
    Scope scope{};
    unsigned world_face{},local_face{},global_face{};
};
constexpr Result classify(unsigned world,unsigned local=0,unsigned global=0) noexcept {
    if(!world||world>world_faces)return {};
    if(world!=1)return !local&&!global?Result{Scope::none,world,0,0}:Result{};
    if(!local||local>10)return {};
    if(local<10){
        if(global)return {};
        return {local==1?Scope::fizzle:Scope::local,world,local,0};
    }
    if(!global||global>10)return {};
    // Local maximum opens a second scale; one means no additional
    // global effect. Ten is the maximum worldwide severity.
    return {global==1?Scope::local:Scope::worldwide,world,local,global};
}
// Read-only die law. Booleans are explicit preflight requirements,
// never proof of war or capability. No shared RNG, no per-polity key,
// and no fresh draw merely because another conflict occurs this year.
inline Result evaluate(std::uint64_t seed,std::uint64_t tick,
        bool admitted_war,bool qualified_capability) noexcept {
    if(!tick||!admitted_war||!qualified_capability)return {};
    Rng identity{seed^domain};Rng decision{identity.next()^annual_world::year_at(tick)};
    std::uint32_t face{};
    if(!decision.bounded(world_faces,face))return {};
    if(face)return classify(face+1);
    const auto local=event_magnitude::roll(decision,true);
    return classify(1,local,local==10?event_magnitude::roll(decision,true):0);
}
}
