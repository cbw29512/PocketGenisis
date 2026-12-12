#pragma once
#include "lab_ecology_fields.hpp"
#include <initializer_list>
#include <memory>
#include <utility>

namespace genesis::storage::lab_ecology {
// Context binds the ecology to the same biological tick and actual
// managed-herd ledger; neither livestock counter is inferred from wildlife.
struct Context {
    std::uint64_t seed{},tick{},captures{},managed_meat{};
};
inline constexpr std::uint32_t magic=0x43454750; // PGEC
#if defined(PG_LAB_MVP_WIRING_EXPERIMENT)
inline constexpr std::uint16_t version=14,rules=14;
#elif defined(PG_LAB_RAW_HIDE_EXPERIMENT)
inline constexpr std::uint16_t version=3,rules=4;
#else
inline constexpr std::uint16_t version=1,rules=2;
#endif
inline constexpr std::size_t size=46+
    std::size_t(width)*height*(21+8*wildlife::species_count
#ifdef PG_LAB_PLANET_ENDOWMENT_EXPERIMENT
        +10
#endif
    )+
    8*(31+8*wildlife::species_count)+4
#ifdef PG_LAB_RAW_HIDE_EXPERIMENT
    +hides::wire_size
#endif
    ;
// Check balances using subtractive arithmetic, not a wrapping sum.
inline bool conserved(std::initializer_list<std::uint64_t> input,
                      std::initializer_list<std::uint64_t> output) noexcept {
    std::uint64_t balance=0;
    for(auto n:input){
        if(n>std::numeric_limits<std::uint64_t>::max()-balance)return false;
        balance+=n;
    }
    for(auto n:output){
        if(n>balance)return false;
        balance-=n;
    }
    return !balance;
}
template<class S> inline bool valid(const S& s,const Context& c) noexcept {
    if(!terrain_probe::valid(s.terrain)||!terrain_resources::valid(s.minerals)||
       !hydrology::valid(s.drainage,s.terrain)||!wildlife::valid(s.wild)||
       !freshwater::valid(s.fish)||s.fish.last_pulse>c.tick)return false;
#ifdef PG_LAB_RAW_HIDE_EXPERIMENT
    if(!hides::valid(s.wild.raw_hides,c.tick))return false;
#endif
    std::uint64_t meat=0,forage=0;
    for(std::size_t i=0;i<s.wild.tiles.size();++i){
        meat+=s.wild.tiles[i].meat;forage+=s.fish.cells[i].forage;
    }
    const auto& f=s.fish;
    return conserved({s.initial_wild,s.ecology.births},
                     {wildlife::population(s.wild),s.ecology.deaths,c.captures})&&
           conserved({s.ecology.meat_created,c.managed_meat},
                     {meat,s.ecology.meals,s.ecology.spoiled})&&
           conserved({f.initial,f.births},{freshwater::population(f),f.deaths,f.caught})&&
           conserved({f.deaths},{f.water_deaths,f.food_deaths})&&
           conserved({f.forage_initial,f.forage_grown},{forage,f.forage_eaten});
}
template<class S> inline Bytes encode(const S& s,const Context& c){
    if(!valid(s,c))throw std::runtime_error("invalid laboratory ecology state");
    Writer out;out.bytes.reserve(size);
    out.field(magic);out.field(version);out.field(rules);
    out.field(width);out.field(height);
    out.field(static_cast<std::uint16_t>(wildlife::species_count));
    out.field(c.seed);out.field(c.tick);out.field(c.captures);out.field(c.managed_meat);
    fields(out,s);out.field(crc32(out.bytes,out.bytes.size()));
    if(out.bytes.size()!=size)throw std::runtime_error("ecology schema size mismatch");
    return std::move(out.bytes);
}
inline std::unique_ptr<Snapshot> decode(const Bytes& bytes,const Context& c){
    if(bytes.size()!=size)throw std::runtime_error("invalid ecology component size");
    const auto end=bytes.size()-4;
    Reader tail{bytes,end,bytes.size()};std::uint32_t checksum{};tail.field(checksum);
    if(checksum!=crc32(bytes,end))throw std::runtime_error("ecology component CRC mismatch");
    Reader in{bytes,0,end};std::uint32_t m{};std::uint16_t v{},law{},x{},y{},species{};
    Context stored{};
    in.field(m);in.field(v);in.field(law);in.field(x);in.field(y);in.field(species);
    in.field(stored.seed);in.field(stored.tick);in.field(stored.captures);in.field(stored.managed_meat);
    if(m!=magic||v!=version||law!=rules||x!=width||y!=height||species!=wildlife::species_count)
        throw std::runtime_error("unsupported ecology component profile");
    if(stored.seed!=c.seed||stored.tick!=c.tick||stored.captures!=c.captures||
       stored.managed_meat!=c.managed_meat)throw std::runtime_error("ecology context mismatch");
    auto candidate=std::make_unique<Snapshot>();
    fields(in,*candidate);
    if(in.pos!=end||!valid(*candidate,c))throw std::runtime_error("invalid ecology component payload");
    return candidate;
}
// Copy only a successfully decoded component into a scratch integrated
// owner. Full integrated admission remains the caller's responsibility.
template<class S> inline void install(S& s,const Snapshot& x){
    s.terrain=x.terrain;s.minerals=x.minerals;s.drainage=x.drainage;
    s.wild=x.wild;s.fish=x.fish;s.ecology=x.ecology;s.initial_wild=x.initial_wild;
}
}
