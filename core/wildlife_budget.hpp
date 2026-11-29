#pragma once
// Included by wildlife.hpp after the existing stock and prey transactions.
namespace genesis::wildlife::budget {
inline constexpr std::array<unsigned,species_count> weights{{4,1,3,6,1,4,4}};
inline unsigned demand(unsigned n,std::size_t k) noexcept {
    return (n*weights[k]+3)/4;
}
inline unsigned supported(unsigned stock,std::size_t k) noexcept {
    return stock*4/weights[k];
}
using Shares=std::array<unsigned,species_count>;
// Proportional stock allocation with a rotating tie order. Integer shares
// sum to at most available stock and never exceed each group's demand.
inline Shares allocate(const Shares& need,unsigned available,unsigned phase) noexcept {
    Shares share{};unsigned total=0;
    for(auto n:need)total+=n;
    if(!total)return share;
    const auto supply=std::min(total,available);
    unsigned prefix=0;
    for(std::size_t j=0;j<species_count;++j){
        const auto k=(j+phase)%species_count;
        share[k]=(prefix+need[k])*supply/total-prefix*supply/total;
        prefix+=need[k];
    }
    return share;
}
inline unsigned prey_food(WildlifeTile& t,unsigned wanted,Totals& out,unsigned phase) noexcept {
    unsigned obtained=0;
    for(unsigned j=0;j<wolf&&obtained<wanted;++j){
        const auto k=(j+phase)%wolf;
        const auto kills=std::min(unsigned(t.count[k]),(wanted-obtained+yield[k]-1)/yield[k]);
        t.count[k]-=kills;obtained+=kills*yield[k];out.predation+=kills;out.deaths+=kills;
    }
    return std::min(obtained,wanted); // unused yield is not granted to another consumer
}
inline unsigned loss(unsigned n,unsigned fed,std::uint64_t tick,std::size_t i,std::size_t k) noexcept {
    const unsigned unfed=n-fed;
    return unfed/8+unsigned((tick/600+i+k)%8<unfed%8);
}
inline void debit(Tile& r,Totals& out,unsigned food,unsigned water) noexcept {
    r.food-=food;r.water-=water;out.food+=food;out.water+=water;
}
inline bool due(std::size_t k,std::uint64_t tick,std::size_t i) noexcept {
    if((tick%ticks_per_year)/(ticks_per_year/4)==3)return false;
    if(k==rabbit||k==chicken)return (tick/600+i)%18==0;
    return breeding_due(k,tick,i);
}
inline void pulse(WildlifeTile& t,Tile& r,Totals& out,std::uint64_t tick,std::size_t i) noexcept {
    Shares plants{},water{},fully{};
    for(std::size_t k=0;k<species_count;++k){
        water[k]=demand(t.count[k],k);
        if(k<wolf)plants[k]=water[k];
    }
    const auto phase=unsigned((tick/600+i)%species_count);
    const auto plant_share=allocate(plants,r.food,phase);
    const auto water_share=allocate(water,r.water,phase);
    // All existing herbivores feed before births. Neither species order nor
    // an early birth can consume another group's allocated share.
    for(std::size_t k=0;k<wolf;++k){
        const unsigned n=t.count[k];
        const unsigned fed=std::min({n,supported(plant_share[k],k),supported(water_share[k],k)});
        debit(r,out,demand(fed,k),demand(fed,k));
        fully[k]=fed==n;
        const auto lost=loss(n,fed,tick,i,k);t.count[k]-=lost;out.deaths+=lost;
    }
    for(std::size_t j=0;j<2;++j){
        const auto k=wolf+(j+phase)%2;
        const unsigned n=t.count[k],can_water=std::min(n,supported(water_share[k],k));
        const auto wanted=demand(can_water,k);
        const auto hunted=prey_food(t,wanted,out,phase);
        const auto plants_eaten=k==bear?std::min(wanted-hunted,unsigned(r.food)):0;
        const auto fed=std::min(can_water,supported(hunted+plants_eaten,k));
        debit(r,out,plants_eaten,demand(fed,k));
        fully[k]=fed==n;
        const auto lost=loss(n,fed,tick,i,k);t.count[k]-=lost;out.deaths+=lost;
    }
    // Recruitment must leave a local resource budget for existing animals.
    // Four pulses ordinarily; autumn reserves the eighteen winter pulses.
    const auto season_index=(tick%ticks_per_year)/(ticks_per_year/4);
    const unsigned reserve=season_index==2?18:4;
    for(std::size_t j=0;j<species_count;++j){
        const auto k=(j+phase)%species_count;
        const unsigned n=t.count[k];
        if(!fully[k]||n<2||!due(k,tick,i))continue;
        unsigned wanted=candidate_offspring(n,group_limit,k);
        if(k==rabbit||k==chicken)wanted=std::min(wanted,std::max(1u,n/4));
        unsigned plant_need=0,water_need=0,prey_energy=0,predator_need=0;
        for(std::size_t m=0;m<species_count;++m){
            water_need+=demand(t.count[m],m);
            if(m<wolf){plant_need+=demand(t.count[m],m);prey_energy+=t.count[m]*yield[m];}
            else predator_need+=demand(t.count[m],m);
        }
        while(wanted){
            const auto cost=demand(wanted,k);
            const auto increase=demand(n+wanted,k)-demand(n,k);
            const bool water_ok=cost+reserve*(water_need+increase)<=r.water;
            const bool food_ok=k<wolf?
                cost+reserve*(plant_need+increase)<=r.food:
                cost+reserve*(predator_need+increase)<=prey_energy;
            if(water_ok&&food_ok)break;
            --wanted;
        }
        if(!wanted)continue;
        const auto cost=demand(wanted,k);
        if(k<wolf)debit(r,out,cost,cost);
        else {prey_food(t,cost,out,phase);debit(r,out,0,cost);}
        t.count[k]+=wanted;out.births+=wanted;
    }
}
} // namespace genesis::wildlife::budget
