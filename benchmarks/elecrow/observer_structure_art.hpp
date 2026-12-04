#pragma once

#include "observer_map.hpp"
#include <array>
#include <cstdint>

namespace genesis::observer {

// Pixel-art silhouettes are deliberately limited to the real construction
// catalog compiled into the integrated world. One row is one screen row;
// the eighth row is reserved for actual construction progress.
struct StructureArt {
    std::array<std::uint8_t,7> body{};
    std::array<std::uint8_t,7> accent{};
    std::uint16_t body_color{},accent_color{};
};

inline constexpr StructureArt structure_art(construction::Kind kind) noexcept {
    switch(kind) {
        case construction::campfire:
            return {{{0x18,0x3C,0x18,0x18,0x7E,0x42,0x3C}},
                    {{0x00,0x18,0x24,0x18,0x00,0x00,0x00}},
                    rgb(224,105,35),rgb(255,218,74)};
        case construction::hut:
            return {{{0x18,0x3C,0x7E,0xFF,0xC3,0xC3,0xFF}},
                    {{0x18,0x24,0x42,0x00,0x00,0x18,0x18}},
                    rgb(126,76,43),rgb(218,170,105)};
        case construction::store:
            return {{{0x3C,0x7E,0xC3,0xDB,0xDB,0xC3,0xFF}},
                    {{0x00,0x00,0x00,0x18,0x18,0x00,0x00}},
                    rgb(166,126,74),rgb(242,213,151)};
#ifdef PG_AGRICULTURE_PROBE
        case construction::field:
            return {{{0x00,0x24,0x24,0x5A,0x24,0x5A,0xFF}},
                    {{0x00,0x18,0x42,0x24,0x42,0x24,0x00}},
                    rgb(105,83,48),rgb(104,210,82)};
#endif
#ifdef PG_IRRIGATION_PROBE
        case construction::channel:
            return {{{0xC3,0xE7,0x3C,0x18,0x18,0x3C,0xE7}},
                    {{0x00,0x00,0x18,0x24,0x24,0x18,0x00}},
                    rgb(126,112,74),rgb(55,174,232)};
#endif
#ifdef PG_LIVESTOCK_PROBE
        case construction::enclosure:
            return {{{0xFF,0x81,0xA5,0x81,0x81,0xA5,0xFF}},
                    {{0x18,0x18,0x18,0x18,0x18,0x18,0x18}},
                    rgb(117,76,43),rgb(222,183,122)};
#endif
        default:
            return {};
    }
}

inline constexpr std::uint8_t structure_mask(const StructureArt& art,
                                              unsigned row) noexcept {
    return row<art.body.size()
        ?static_cast<std::uint8_t>(art.body[row]|art.accent[row]):0;
}

inline constexpr bool structure_has_pixel(const StructureArt& art,
                                           unsigned x,unsigned y) noexcept {
    return x<8&&y<art.body.size()&&
        (structure_mask(art,y)&static_cast<std::uint8_t>(0x80u>>x))!=0;
}

inline constexpr unsigned structure_progress_pixels(construction::Stage stage,
        unsigned work,unsigned required) noexcept {
    if(stage==construction::Stage::empty||!required)return 0;
    if(stage==construction::Stage::complete)return 8;
    const auto pixels=(work*8u+required-1u)/required;
    return pixels>8?8:pixels;
}

// Abandoned work is shown as deterministic broken masonry, never as a
// randomly generated ruin. This is a visual mask only.
inline constexpr bool structure_ruin_gap(unsigned slot,unsigned x,unsigned y) noexcept {
    return ((slot*3u+x*5u+y*7u)&3u)==0;
}

inline const char* structure_stage_label(construction::Stage stage) noexcept {
    switch(stage) {
        case construction::Stage::empty:return "Empty";
        case construction::Stage::building:return "Building";
        case construction::Stage::complete:return "Complete";
        case construction::Stage::abandoned:return "Abandoned";
    }
    return "Unknown";
}

inline int structure_slot_at(const integrated::State& state,std::size_t tile) noexcept {
    for(unsigned slot=0;slot<construction::site_count;++slot) {
        const auto& site=state.sites.sites[slot];
        if(site.stage!=construction::Stage::empty&&site.tile==tile)return static_cast<int>(slot);
    }
    return -1;
}

} // namespace genesis::observer
