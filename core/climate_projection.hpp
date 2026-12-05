#pragma once
#include <cstdint>
#include <cstddef>

namespace genesis::climate {
// Candidate pure climate projection. Model latitude is derived from map row;
// temperatures use tenths of Celsius, never unsigned percentages.
// No RNG, persistent state, or changes to legacy simulation rules.
inline constexpr int absolute(int n) noexcept { return n<0?-n:n; }
inline constexpr int latitude_magnitude(unsigned row,unsigned rows) noexcept {
    if(rows<2||row>=rows)return 0;
    // Stretch the model's climate bands without changing the map dimensions.
    // Edge-to-equator distance is measured in thousandths; integer arithmetic only.
    const auto edge=std::uint64_t(rows)-1;
    const auto twice=std::uint64_t(row)*2;
    const int distance=int((twice>edge?twice-edge:edge-twice)*1000/edge);
    // Each boundary joins the next segment continuously: 23, 60, 75 degrees.
    return distance<300?distance*23/300:
           distance<700?23+(distance-300)*37/400:
           distance<900?60+(distance-700)*15/200:
                        75+(distance-900)*15/100;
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
// Continuous seasonal projection using the existing biological year.
// The calendar starts at spring's beginning; the temperature wave peaks
// at the middle of summer and bottoms in midwinter. Linear interpolation is a
// deterministic low-cost candidate, not a calibrated solar model.
inline constexpr std::uint64_t biological_year=43200;
inline constexpr int seasonal_wave(std::uint64_t tick) noexcept {
    constexpr int quarter=int(biological_year/4);
    const auto phase=int((tick%biological_year+biological_year-biological_year/8)%biological_year);
    return phase<quarter?phase*1000/quarter:
           phase<3*quarter?1000-(phase-quarter)*1000/quarter:
           -1000+(phase-3*quarter)*1000/quarter;
}
inline constexpr unsigned local_season(std::uint64_t tick,unsigned row,
                                       unsigned rows) noexcept {
    const unsigned global=unsigned((tick%biological_year)/(biological_year/4));
    return rows>1&&row<rows&&2*row>rows-1?(global+2)%4:global;
}
// Sanctuary climate is independent of altitude, season and latitude.
inline constexpr int sanctuary_temperature=220; // Tenths of Celsius, provisional comfort target.
inline constexpr int ambient_at_tick(unsigned row,unsigned rows,
                                      unsigned elevation,std::uint64_t tick,
                                      bool sanctuary=false) noexcept {
    if(rows<2||row>=rows||elevation>255)return 0;
    if(sanctuary)return sanctuary_temperature;
    const int lat=latitude_magnitude(row,rows);
    const int hemisphere=2*row<rows-1?1:-1;
    return ambient(row,rows,elevation,0)+
           (lat*180/90)*seasonal_wave(tick)*hemisphere/1000;
}

}
