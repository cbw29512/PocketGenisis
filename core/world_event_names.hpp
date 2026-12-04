#pragma once
#include <array>
#include <string_view>

namespace genesis::event_spectrum {
// Immutable, versioned title data. Displayed d1000 face is the stable ID;
// names are chronicle titles, never authority to create a physical effect.
inline constexpr unsigned title_catalog_version=1;
inline constexpr std::array<std::string_view,1000> titles{{
#include "event_names/faces_0001_0100.inc"
#include "event_names/faces_0101_0200.inc"
#include "event_names/faces_0201_0300.inc"
#include "event_names/faces_0301_0400.inc"
#include "event_names/faces_0401_0500.inc"
#include "event_names/faces_0501_0600.inc"
#include "event_names/faces_0601_0700.inc"
#include "event_names/faces_0701_0800.inc"
#include "event_names/faces_0801_0900.inc"
#include "event_names/faces_0901_1000.inc"
}};
constexpr std::string_view title(unsigned face) noexcept {
    return face>=1&&face<=titles.size()?titles[face-1]:std::string_view{};
}
static_assert(title(594)=="Year of the Vorpal Bunny");
static_assert(title(595)=="Soothing North Winds");
static_assert(title(596)=="Bigfoot Discovered");
}
