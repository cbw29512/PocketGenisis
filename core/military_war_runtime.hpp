#pragma once
#include "military_war_schedule.hpp"
#include <memory>
#include <stdexcept>

namespace genesis::military::war::runtime {
inline constexpr unsigned version=1;
using Sink=bool(*)(void*,const Batch&) noexcept;
class Binding;
inline Binding* active=nullptr;
// One segment owns the scratch and evidence reservation. No per-tick
// allocation, and no additional random stream or unrecorded war.
class Binding {
    std::unique_ptr<Scratch> scratch_;
    void* context_;
    Sink sink_;
public:
    Binding(void* context,Sink sink):context_(context),sink_(sink){
        if(active||!context||!sink)throw std::runtime_error("invalid war history binding");
        scratch_=std::make_unique<Scratch>();
        active=this;
    }
    Binding(const Binding&)=delete;
    Binding& operator=(const Binding&)=delete;
    ~Binding(){active=nullptr;}
    Scratch* scratch() noexcept{return scratch_.get();}
    bool reserve(const Batch& b) const noexcept{return sink_(context_,b);}
};
inline Status finish(World& w,const discovery::State& knowledge,
        const construction::State& sites,multi_field::State& farms,
        const housing::State& homes,equipment::Book& stock,hides::Store& materials,
        injury::runtime::Registry& wounds,const founder_policy::Sanctuary* sanctuary) noexcept {
    if(!w.tick||w.tick%ticks_per_year)return Status::no_war;
    return schedule(w,knowledge,sites,farms,homes,stock,materials,wounds,sanctuary,
        active?active->scratch():nullptr,[](const Batch& b) noexcept{
            return active&&active->reserve(b);
        });
}
}
