#pragma once

#include "observer_map.hpp"
#include "observer_pixel_status.hpp"
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

namespace genesis::observer {

// The 800x480 map shows all 100x60 world tiles at once. Each 8x8 tile cell
// therefore has 64 one-pixel citizen positions. This layout is transient,
// deterministic observer state; it never changes Citizen coordinates.
class PixelLayout {
    static_assert(tile_px==8&&width*tile_px==800&&height*tile_px==480,
                  "one-pixel layout requires the fixed 800x480 / 100x60 map");
    static constexpr std::size_t tile_count=std::size_t(width)*height;
    static constexpr std::uint8_t hidden=0xff;
    // During slot assignment this is a 64-bit occupancy mask. Once all
    // slots are assigned, it is reused for a deterministic per-tile visual hash.
    std::array<std::uint64_t,tile_count> tile_state_{};
    std::array<std::uint8_t,live_capacity> slots_{};
    std::size_t overflow_{};

    void assign(const World& world,const Citizen& citizen) noexcept {
        if(!citizen.health||citizen.x>=width||citizen.y>=height)return;
        const auto live=live_slot(world,citizen.id);
        if(live>=slots_.size())return;
        const auto tile=std::size_t(citizen.y)*width+citizen.x;
        auto& mask=tile_state_[tile];
        const unsigned preferred=static_cast<unsigned>(citizen.id&63u);
        for(unsigned probe=0;probe<64;++probe) {
            const unsigned slot=(preferred+probe)&63u;
            const auto bit=std::uint64_t{1}<<slot;
            if(mask&bit)continue;
            mask|=bit;
            slots_[live]=static_cast<std::uint8_t>(slot);
            return;
        }
        // A single 8x8 tile cannot physically display more than 64 people.
        // Keep the simulation population untouched and report visual overflow.
        ++overflow_;
    }

public:
    static constexpr unsigned pixels_per_tile=64;

    void build(const World& world) noexcept {
        tile_state_.fill(0);
        slots_.fill(hidden);
        overflow_=0;
        for(const auto& founder:world.founders)assign(world,founder);
        const auto count=std::min(world.descendant_count,world.descendants.size());
        for(std::size_t i=0;i<count;++i)assign(world,world.descendants[i]);

        // Slot assignment is complete. Reuse the occupancy storage as a
        // stable visual signature so unchanged tiles need no background redraw.
        constexpr std::uint64_t offset=14695981039346656037ULL;
        constexpr std::uint64_t prime=1099511628211ULL;
        tile_state_.fill(offset);
        const auto hash_resident=[&](const Citizen& citizen) noexcept {
            if(!citizen.health||citizen.x>=width||citizen.y>=height)return;
            const auto live=live_slot(world,citizen.id);
            if(live>=slots_.size()||slots_[live]==hidden)return;
            auto& hash=tile_state_[std::size_t(citizen.y)*width+citizen.x];
            hash^=citizen.id;hash*=prime;
            hash^=slots_[live];hash*=prime;
            hash^=pixel_status_color(primary_pixel_status(citizen));hash*=prime;
        };
        for(const auto& founder:world.founders)hash_resident(founder);
        for(std::size_t i=0;i<count;++i)hash_resident(world.descendants[i]);
    }

    // Add actual construction state in one site-count pass, not one
    // site scan per map tile. The resulting signature stays in tile_state_.
    void build(const integrated::State& state) noexcept {
        build(state.world);
        constexpr std::uint64_t prime=1099511628211ULL;
        for(unsigned slot=0;slot<construction::site_count;++slot) {
            const auto& site=state.sites.sites[slot];
            if(site.stage==construction::Stage::empty||site.tile>=tile_count)continue;
            auto& hash=tile_state_[site.tile];
            hash^=UINT64_C(0x5354525543545552);hash*=prime;
            hash^=slot;hash*=prime;
            hash^=static_cast<std::uint8_t>(construction::kind_at(slot));hash*=prime;
            hash^=static_cast<std::uint8_t>(site.stage);hash*=prime;
            hash^=site.work;hash*=prime;
        }
    }

    std::uint64_t tile_signature(std::size_t tile) const noexcept {
        return tile<tile_count?tile_state_[tile]:0;
    }

    bool position(const World& world,const Citizen& citizen,int& screen_x,
                  int& screen_y) const noexcept {
        if(citizen.x>=width||citizen.y>=height)return false;
        const auto live=live_slot(world,citizen.id);
        if(live>=slots_.size())return false;
        const auto slot=slots_[live];
        if(slot==hidden)return false;
        screen_x=int(citizen.x)*int(tile_px)+int(slot&7u);
        screen_y=int(citizen.y)*int(tile_px)+int(slot>>3);
        return true;
    }

    std::size_t overflow_count() const noexcept {return overflow_;}
};

// The mode is observer-only and never changes the layout or simulation.
enum class InspectMode { pixel, tile };
struct PixelMarker {std::uint64_t id;int x,y;};
struct MapSelection {std::uint64_t pixel{};std::size_t tile_plus_one{};};
inline MapSelection pick_map(int x,int y,InspectMode mode,
        const PixelMarker* marks,std::size_t count) noexcept {
    if(x<0||y<0||x>=int(width*tile_px)||y>=int(height*tile_px))return {};
    const int tx=x/int(tile_px),ty=y/int(tile_px);
    if(mode==InspectMode::pixel){
        int best=2*int(tile_px)*int(tile_px);
        std::uint64_t chosen=0;
        for(std::size_t i=0;i<count;++i){
            const auto& m=marks[i];
            if(m.x/int(tile_px)!=tx||m.y/int(tile_px)!=ty)continue;
            const int dx=x-m.x,dy=y-m.y,d=dx*dx+dy*dy;
            if(d<best){best=d;chosen=m.id;}
        }
        if(chosen)return {chosen,0};
    }
    return {0,1+std::size_t(ty)*width+std::size_t(tx)};
}

struct TileResidents {unsigned actual{},visible{};};
inline TileResidents tile_residents(const World& world,const PixelLayout& layout,
                                    std::size_t tile) noexcept {
    TileResidents result{};
    if(tile>=world.tiles.size())return result;
    const auto add=[&](const Citizen& citizen) noexcept {
        if(!citizen.health||citizen.x!=tile%width||citizen.y!=tile/width)return;
        ++result.actual;
        int x{},y{};
        result.visible+=layout.position(world,citizen,x,y);
    };
    for(const auto& c:world.founders)add(c);
    const auto count=std::min(world.descendant_count,world.descendants.size());
    for(std::size_t i=0;i<count;++i)add(world.descendants[i]);
    return result;
}

} // namespace genesis::observer
