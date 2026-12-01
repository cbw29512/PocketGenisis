#pragma once
#include <cstdint>
#include <cstddef>

namespace genesis::climate {
// Candidate pure climate projection. Latitude is derived from map row;
// temperatures use tenths of Celsius, never unsigned percentages.
// No RNG, persistent state, or changes to legacy simulation rules.
inline constexpr int absolute(int n) noexcept { return n<0?-n:n; }
inline constexpr int latitude_magnitude(unsigned row,unsigned rows) noexcept {
    if(rows<2||row>=rows)return 0;
    return absolute(int(2*row)-int(rows-1))*90/int(rows-1);
}
enum class Zone : std::uint8_t { tropical, temperate, subpolar, polar };
inline constexpr Zone zone(unsigned row,unsigned rows) noexcept {
    const int lat=latitude_magnitude(row,rows);
    return lat<23?Zone::tropical:lat<60?Zone::temperate:lat<75?Zone::subpolar:Zone::polar;
}
// Provisional calibration: equator 28 C, pole -20 C; opposite
// hemispheres have opposite seasonal offsets. Elevation is a normalized
// terrain byte, not metres. Do not activate without physical calibration.
inline constexpr int ambient(unsigned row,unsigned rows,unsigned elevation,
                             unsigned season) noexcept {
    if(rows<2||row>=rows||elevation>255||season>3)return 0;
    const int lat=latitude_magnitude(row,rows);
    const int amplitude=lat*180/90;
    const int hemisphere=2*row<rows-1?1:-1;
    const int seasonal=season==1?amplitude*hemisphere:
                       season==3?-amplitude*hemisphere:0;
    return 280-lat*480/90-int(elevation)*100/255+seasonal;
}
}
