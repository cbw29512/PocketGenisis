#pragma once
#include "lab_citizen_fields.hpp"
#include <memory>
#include <utility>

namespace genesis::storage::lab_biology {
// Private biological component only. It does not admit the integrated
// terrain/economy checkpoint or the external-history storage profile.
inline constexpr std::uint32_t magic=0x424c4750; // PGLB
#ifdef PG_PHYSICAL_SURFACE_PROBE
inline constexpr std::uint16_t version=2;
inline constexpr std::size_t surface_bytes=3+std::size_t(width)*height*3;
#else
inline constexpr std::uint16_t version=1;
inline constexpr std::size_t surface_bytes=0;
#endif
#ifdef PG_LAB_PRIMITIVE_MORTALITY
inline constexpr std::uint16_t rules=2;
#else
inline constexpr std::uint16_t rules=1;
#endif
inline constexpr std::size_t fixed_bytes=4+2+2+2+2+2+2+8*4+
    stream_count*8+std::size_t(width)*height*8+surface_bytes+
    2*citizen_bytes+3*2+7*8+4;
inline constexpr std::size_t limit=fixed_bytes+descendant_capacity*citizen_bytes+
    history_capacity*(citizen_bytes+9)+pregnancy_capacity*24;
template<class IO,class W> inline void world_fields(IO& io,W& w){
    io.field(w.seed);io.field(w.tick);io.field(w.next_citizen_id);io.field(w.lost_gestations);
#ifdef PG_PHYSICAL_SURFACE_PROBE
    io.field(w.sea_level);io.field(w.surface_rules);
#endif
    for(auto& rng:w.streams)io.field(rng.state);
    for(auto& tile:w.tiles){
        io.field(tile.food);io.field(tile.wood);io.field(tile.water);io.field(tile.stone);
#ifdef PG_PHYSICAL_SURFACE_PROBE
        io.field(tile.surface);io.field(tile.water_body_id);
#endif
    }
    for(auto& founder:w.founders)citizen_fields(io,founder);
    io.count(w.descendant_count,descendant_capacity);
    for(std::size_t i=0;i<w.descendant_count;++i)citizen_fields(io,w.descendants[i]);
    io.count(w.archive_count,history_capacity);
    for(std::size_t i=0;i<w.archive_count;++i){
        auto& d=w.archive[i];citizen_fields(io,d.citizen);io.field(d.death_tick);io.field(d.cause);
    }
    io.count(w.pregnancy_count,pregnancy_capacity);
    for(std::size_t i=0;i<w.pregnancy_count;++i){
        auto& p=w.pregnancies[i];io.field(p.parent1);io.field(p.parent2);io.field(p.due_tick);
    }
    auto& s=w.supplies;
    io.field(s.gathered_food);io.field(s.gathered_water);
    io.field(s.consumed_food);io.field(s.consumed_water);
    io.field(s.shared_food);io.field(s.shared_water);io.field(s.spoiled_food);
}
inline bool valid(const World& w) noexcept {
    return valid_population(w)&&portable::valid_ledger(w);
}
inline Bytes encode(const World& w){
    if(!valid(w))throw std::runtime_error("invalid lab biological world");
    Writer out;
    const auto bytes=fixed_bytes+w.descendant_count*citizen_bytes+
        w.archive_count*(citizen_bytes+9)+w.pregnancy_count*24;
    out.bytes.reserve(bytes);
    out.field(magic);out.field(version);out.field(rules);
    out.field(width);out.field(height);
    out.field(static_cast<std::uint16_t>(descendant_capacity));
    out.field(static_cast<std::uint16_t>(history_capacity));
    world_fields(out,w);out.field(crc32(out.bytes,out.bytes.size()));
    if(out.bytes.size()!=bytes)throw std::runtime_error("lab biology schema size mismatch");
    return std::move(out.bytes);
}
inline std::unique_ptr<World> decode(const Bytes& bytes,std::uint64_t seed,std::uint64_t tick){
    if(bytes.size()<fixed_bytes||bytes.size()>limit)
        throw std::runtime_error("invalid biological component size");
    const auto end=bytes.size()-4;
    Reader tail{bytes,end,bytes.size()};std::uint32_t checksum{};
    tail.field(checksum);
    if(checksum!=crc32(bytes,end))throw std::runtime_error("biological component CRC mismatch");
    Reader in{bytes,0,end};
    std::uint32_t m{};std::uint16_t v{},law{},x{},y{},active{},history{};
    in.field(m);in.field(v);in.field(law);in.field(x);in.field(y);
    in.field(active);in.field(history);
    if(m!=magic||v!=version||law!=rules||x!=width||y!=height||
       active!=descendant_capacity||history!=history_capacity)
        throw std::runtime_error("incompatible biological component profile");
    // Scratch owner: a failed parse cannot overwrite the running world.
    auto w=std::make_unique<World>();world_fields(in,*w);
    if(in.pos!=end||w->seed!=seed||w->tick!=tick||!valid(*w))
        throw std::runtime_error("invalid biological component payload or identity");
    return w;
}
}
