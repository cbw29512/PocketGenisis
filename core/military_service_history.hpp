#pragma once
#include "military_service.hpp"

namespace genesis::military::service_history {
// Observation only: staging a service Book never emits history. Only
// canonical owners call publish after their physical/state commit.
inline constexpr unsigned version=1;
enum class Kind : std::uint8_t { enlisted,promoted,appointed,revoked,replaced,exited };
struct Receipt {
    std::uint64_t tick{},pixel{};
    Kind kind{};
    service::Book before{},after{};
};
inline void* context=nullptr;
inline void (*sink)(void*,const Receipt&) noexcept=nullptr;
inline void publish(std::uint64_t tick,std::uint64_t pixel,Kind kind,
        const service::Book& before,const service::Book& after) noexcept {
    if(sink)sink(context,{tick,pixel,kind,before,after});
}
inline bool valid(const Receipt& r) noexcept {
    const auto& a=r.before;const auto& b=r.after;
    if(!r.tick||r.pixel<3||!service::valid(a,r.pixel,0,r.tick)||
       !service::valid(b,r.pixel,0,r.tick)||!service::runtime_admitted(a)||
       !service::runtime_admitted(b))return false;
    if(r.kind==Kind::enlisted)return a.status!=service::Status::active&&
        b.status==service::Status::active&&b.enlisted==r.tick&&
        a.terms<UINT64_MAX&&b.terms==a.terms+1;
    if(a.status!=service::Status::active||a.organization!=b.organization||
       a.enlisted!=b.enlisted||a.terms!=b.terms)return false;
    switch(r.kind){
    case Kind::promoted:return b.status==a.status&&b.last_promotion==r.tick&&
        unsigned(b.grade)==unsigned(a.grade)+1;
    case Kind::appointed:return b.status==a.status&&!a.command_since&&
        b.command_since==r.tick&&b.grade==service::Grade::band_leader;
    case Kind::revoked:return b.status==a.status&&a.command_since&&!b.command_since&&a.grade==b.grade;
    case Kind::replaced:return b.status==a.status&&b.replacement_tick==r.tick&&
        service::current_asset(a)!=service::current_asset(b);
    case Kind::exited:return b.status!=service::Status::active&&
        b.status!=service::Status::never&&b.ended==r.tick;
    default:return false;
    }
}
inline const char* name(Kind k) noexcept {
    switch(k){
    case Kind::enlisted:return "enlisted";
    case Kind::promoted:return "promoted";
    case Kind::appointed:return "appointed";
    case Kind::revoked:return "revoked";
    case Kind::replaced:return "replaced";
    case Kind::exited:return "exited";
    }
    return "invalid";
}
}
