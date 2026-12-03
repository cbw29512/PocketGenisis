#pragma once
#include <array>
#include <cstdint>
namespace genesis::annual_world {
enum class Category : std::uint8_t { normal,favorable,unfavorable,neutral,exceptional };
struct Definition {
    const char* id;
    unsigned faces;
    Category category;
    const char* title;
    const char* alternate;
    unsigned food,water,wood;
    bool enabled;
    unsigned fish_births=100,wild_births=100;
    unsigned duration_years=0; // Zero means an instantaneous or neutral event.
    unsigned disease_exposure=100;
    unsigned winter_forage=100,summer_evaporation=100;
    unsigned livestock_births=100;
};
// Reserved entries cannot claim effects or produce fictional disasters.
// Their faces resolve to ordinary conditions until the real mechanic exists.
inline constexpr std::array<Definition,62> catalog{{
    {"normal",604,Category::normal,"An Ordinary Chapter","Life Goes On",100,100,100,true},
    {"mild_winter",12,Category::favorable,"The Gentle Winter","The Winter of Mercy",100,100,100,true,100,100,1,100,105,100},
    {"favorable_growth",12,Category::favorable,"The Season of Plenty","The Green Fortune",105,100,100,true,100,100,1},
    {"gentle_rainfall",10,Category::favorable,"The Gift of Rain","The Returning Waters",100,105,100,true,100,100,1},
    {"extended_autumn",10,Category::favorable,"The Lingering Autumn","The Golden Days",100,100,100,false},
    {"fertile_soil",9,Category::favorable,"The Generous Earth","The Richened Fields",100,100,100,false},
    {"wild_food_abundance",9,Category::favorable,"The Wild Bounty","The Green Harvest",105,100,100,true,100,100,1},
    {"fish_breeding_boom",8,Category::favorable,"The Silver Waters","The Year of the Shoals",100,100,100,true,105,100,1},
    {"wildlife_breeding_boom",8,Category::favorable,"The Great Awakening","The Growing Herds",100,100,100,true,100,105,1},
    {"favorable_winds",7,Category::favorable,"The Breath of the World","The Cleansing Wind",100,100,100,false},
    {"low_pests",7,Category::favorable,"The Quiet Fields","The Peaceful Harvest",100,100,100,false},
    {"groundwater_recharge",6,Category::favorable,"The Deep Waters Rise","The Gift Below",100,100,100,false},
    {"forest_growth",6,Category::favorable,"The Greenwood Rising","The Flourishing Forest",100,100,105,true,100,100,1},
    {"ocean_bounty",5,Category::favorable,"The Ocean's Gift","The Generous Sea",100,100,100,false},
    {"pollination_boom",5,Category::favorable,"The Buzzing Fields","The Dance of the Pollinators",100,100,100,false},
    {"low_wildfire_risk",4,Category::favorable,"The Quiet Forest","The Unburned Season",100,100,100,false},
    {"sunshine",4,Category::favorable,"The Golden Sun","The Days of Light",100,100,100,false},
    {"strong_winds",3,Category::favorable,"The Mighty Wind","The Turning Air",100,100,100,false},
    {"river_nutrients",3,Category::favorable,"The River's Gift","The Rich Banks",100,100,100,false},
    {"disease_decline",2,Category::favorable,"The Quiet Fever","The Breath of Relief",100,100,100,true,100,100,1,95},
    {"exposed_minerals",2,Category::favorable,"The Earth Reveals Its Secrets","The Opened Vein",100,100,100,false},
    {"harsh_winter",15,Category::unfavorable,"The White Silence","The Long Cold",100,100,100,true,100,100,1,100,95,100},
    {"hot_summer",14,Category::unfavorable,"The Burning Summer","The Sun's Wrath",100,100,100,true,100,100,1,100,100,105},
    {"poor_rainfall",12,Category::unfavorable,"The Silent Rains","The Thirsting",100,95,100,true,100,100,1},
    {"late_frost",12,Category::unfavorable,"The Frost's Return","The Bitter Spring",100,100,100,false},
    {"early_winter",10,Category::unfavorable,"Winter Comes Early","The Stolen Autumn",100,100,100,false},
    {"insect_infestation",10,Category::unfavorable,"The Hungry Swarm","The Crawling Tide",100,100,100,false},
    {"poor_wildlife_breeding",9,Category::unfavorable,"The Empty Dens","The Quiet Wilds",100,100,100,true,100,95,1},
    {"poor_fish_breeding",9,Category::unfavorable,"The Silent Shoals","The Empty Waters",100,100,100,true,95,100,1},
    {"thunderstorms",8,Category::unfavorable,"The Sky's Fury","The Thunder March",100,100,100,false},
    {"flooding",8,Category::unfavorable,"The Rising Waters","The River Unbound",100,100,100,false},
    {"drought",7,Category::unfavorable,"The Thirsting Earth","The Year of Dust",95,95,100,true,100,100,1},
    {"wildfire",7,Category::unfavorable,"The Red Horizon","The Burning Woods",100,100,100,false},
    {"stagnant_air",6,Category::unfavorable,"The Heavy Air","The Stillness Above",100,100,100,false},
    {"livestock_disease",6,Category::unfavorable,"The Ailing Herds","The Silent Pastures",100,100,100,true,100,100,1,100,100,100,95},
    {"ocean_storm",5,Category::unfavorable,"The Ocean's Fury","The Roaring Sea",100,100,100,false},
    {"landslide",5,Category::unfavorable,"The Falling Hills","The Moving Earth",100,100,100,false},
    {"dust_storm",4,Category::unfavorable,"The Veil of Dust","The Brown Horizon",100,100,100,false},
    {"earthquake",3,Category::unfavorable,"The Great Trembling","The Shaken Earth",100,100,100,false},
    {"tsunami",2,Category::unfavorable,"The Wall of Water","The Ocean Unbound",100,100,100,false},
    {"volcanic_eruption",1,Category::unfavorable,"The Mountain's Fury","The Ashen Sky",100,100,100,false},
    {"meteor_shower",10,Category::neutral,"The Night of Falling Stars","The Silver Rain",100,100,100,true},
    {"rainbow",10,Category::neutral,"The Bridge of Color","The Painted Horizon",100,100,100,true},
    {"unusual_clouds",9,Category::neutral,"The Wandering Shapes","The Sky's Canvas",100,100,100,true},
    {"sunset",9,Category::neutral,"The Crimson Farewell","The Ember Sky",100,100,100,true},
    {"sunrise",8,Category::neutral,"The Golden Dawn","The First Light",100,100,100,true},
    {"double_rainbow",8,Category::neutral,"The Twin Arches","The Double Crown",100,100,100,true},
    {"bird_formations",7,Category::neutral,"The Winged Parade","The Skyborne Dance",100,100,100,true},
    {"clear_night",7,Category::neutral,"A Thousand Lights","The Crystal Night",100,100,100,true},
    {"wildflowers",6,Category::neutral,"The Painted Meadow","The Flower Carpet",100,100,100,true},
    {"animal_gathering",6,Category::neutral,"The Wild Assembly","The Gathering of Paws",100,100,100,true},
    {"colorful_autumn",5,Category::neutral,"The Copper Canopy","The Scarlet Leaves",100,100,100,true},
    {"fog",5,Category::neutral,"The Wandering Mist","The Silver Veil",100,100,100,true},
    {"lunar_eclipse",4,Category::neutral,"The Hidden Moon","The Moon's Shadow",100,100,100,true},
    {"solar_eclipse",4,Category::neutral,"The Day the Sun Disappeared","The Shadow of Noon",100,100,100,true},
    {"aurora",3,Category::neutral,"The Dancing Heavens","The Ribbons of Light",100,100,100,true},
    {"bright_comet",3,Category::neutral,"The Celestial Wanderer","The Star with a Tail",100,100,100,true},
    {"planetary_alignment",2,Category::neutral,"The Celestial Gathering","The Meeting of Worlds",100,100,100,true},
    {"moon_color",2,Category::neutral,"The Painted Moon","The Copper Moon",100,100,100,true},
    {"atmospheric_halo",1,Category::neutral,"The Ring of Light","The Celestial Crown",100,100,100,true},
    {"ocean_glow",1,Category::neutral,"The Sea of Stars","The Glimmering Tide",100,100,100,true},
    {"meteor_impact",1,Category::exceptional,"A Gift from the Stars","Iron from the Heavens",100,100,100,true}
}};
inline constexpr unsigned faces=1000;
inline constexpr unsigned max_duration_years() noexcept {
    unsigned maximum=0;
    for(const auto& d:catalog)if(d.enabled&&d.duration_years>maximum)maximum=d.duration_years;
    return maximum;
}
inline constexpr bool valid_durations() noexcept {
    for(const auto& d:catalog){
        const bool modifies=d.food!=100||d.water!=100||d.wood!=100||
                            d.fish_births!=100||d.wild_births!=100||d.disease_exposure!=100||
                            d.winter_forage!=100||d.summer_evaporation!=100||d.livestock_births!=100;
        if(modifies!=(d.enabled&&d.duration_years>0))return false;
        if(d.duration_years&&d.category!=Category::favorable&&d.category!=Category::unfavorable)return false;
    }
    return true;
}
static_assert(valid_durations(),"temporary effects need explicit whole-year durations");
inline constexpr unsigned total_faces() noexcept {
    unsigned n=0;for(const auto& d:catalog)n+=d.faces;return n;
}
static_assert(total_faces()==faces,"annual world catalog must cover exactly d1000");
inline constexpr unsigned selection(unsigned roll) noexcept {
    if(roll>=faces)return 0;
    for(unsigned i=0;i<catalog.size();++i){
        if(roll<catalog[i].faces)return i;
        roll-=catalog[i].faces;
    }
    return 0;
}
inline constexpr const Definition& selected(unsigned roll) noexcept {
    return catalog[selection(roll)];
}
inline constexpr const Definition& effective(unsigned roll) noexcept {
    const auto& d=selected(roll);return d.enabled?d:catalog[0];
}
}
