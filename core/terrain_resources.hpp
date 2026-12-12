#pragma once
// Isolated resource-generation candidate, not normal world initialization.
#include "terrain_probe.hpp"
#include <cstdlib>

namespace genesis::terrain_resources {
#if defined(PG_ADVANCED_GEOLOGY_LAB_PROBE) || defined(PG_LAB_PLANET_ENDOWMENT_EXPERIMENT)
#if !defined(PG_DISPOSABLE_SCALE_PROBE) || defined(ARDUINO) || defined(ESP_PLATFORM) || defined(PG_ELECROW_GENESIS_TRIAL)
#error "Advanced geology requires an isolated disposable host profile"
#endif
#endif
enum class Mineral : std::uint8_t {none,clay,copper,tin,iron,coal,gold,silver,gem,
#if defined(PG_ADVANCED_GEOLOGY_LAB_PROBE) || defined(PG_LAB_PLANET_ENDOWMENT_EXPERIMENT)
    petroleum,natural_gas,uranium,lithium,rare_earths,
#endif
    count};
inline constexpr unsigned legacy_mineral_count=9;
#ifdef PG_LAB_PLANET_ENDOWMENT_EXPERIMENT
inline constexpr unsigned planet_endowment_version=1;
#endif
struct Deposit {
    std::uint16_t remaining{};
    Mineral kind{};
    std::uint8_t discovered{}; // Hidden until genuine prospecting; no UI leak.
#ifdef PG_LAB_PLANET_ENDOWMENT_EXPERIMENT
    std::uint8_t survey_progress{}; // Includes surveyed empty tiles.
    // Compact local mine preparation, stock and tool state. No separate
    // per-career world, no per-Pixel resource array.
    std::uint16_t mined_total{};
    std::uint8_t mine_progress{},ore_bin{},mine_tool{};
    // Source-owned ore stockpile, on an adjacent physical land tile.
    // One-based tile reference keeps zero as no prepared stockpile.
    std::uint16_t store_tile{};
    std::uint8_t store_progress{},stored_ore{};
#endif
};
#ifdef PG_LAB_PLANET_ENDOWMENT_EXPERIMENT
static_assert(sizeof(Deposit)<=16,"bounded mineral survey map storage");
#else
static_assert(sizeof(Deposit)==4,"bounded mineral map storage");
#endif
inline constexpr unsigned survey_ticks=3;
inline constexpr unsigned mine_build_ticks=8,mine_wood_cost=4,mine_stone_cost=3;
inline constexpr std::uint16_t mine_bin_capacity=32;
inline constexpr unsigned ore_store_build_ticks=6,ore_store_wood_cost=6,ore_store_stone_cost=2;
inline constexpr std::uint16_t ore_store_capacity=48;
#ifdef PG_LAB_PLANET_ENDOWMENT_EXPERIMENT
inline constexpr unsigned cell_count=std::size_t(width)*height;
inline bool adjacent(unsigned a,unsigned b) noexcept {
    return a<cell_count&&b<cell_count&&
        (std::abs(int(a%width)-int(b%width))+std::abs(int(a/width)-int(b/width))==1);
}
inline std::array<unsigned,4> neighbors(unsigned a) noexcept {
    const unsigned x=a%width,y=a/width;
    return {x?a-1:cell_count,x+1<unsigned(width)?a+1:cell_count,
            y?a-width:cell_count,y+1<unsigned(height)?a+width:cell_count};
}
#endif
// Same physical survey primitive for isolated mines and unified prospecting.
inline constexpr bool basic_survey_kind(Mineral kind) noexcept {
    return unsigned(kind)>0&&unsigned(kind)<legacy_mineral_count;
}
inline bool survey_step(Deposit& d,unsigned& progress,bool reveal=true) noexcept {
    if(progress>=survey_ticks||d.discovered)return false;
    ++progress;
    if(progress==survey_ticks&&d.kind!=Mineral::none&&reveal)d.discovered=1;
    return true;
}
struct State {std::array<Deposit,std::size_t(width)*height> deposits{};};
// Relative initial availability by biome, applied to the existing seeded
// tile stocks. These are provisional ecological coefficients, not geology
// or a guarantee that all resources occur in every world.
struct Profile {unsigned food,wood,water,stone;};
inline constexpr std::array<Profile,5> profiles{{
    {85,55,100,45}, // lowland (not necessarily water)
    {100,40,80,60}, // grassland
    {90,100,85,45}, // forest
    {35,15,30,80},  // dryland
    {50,30,50,100}  // highland
}};
inline std::uint16_t scaled(std::uint16_t v,unsigned percent) noexcept {
    return static_cast<std::uint16_t>(unsigned(v)*percent/100);
}
inline Tile stock_for(Tile t,terrain_probe::Biome biome) noexcept {
    const auto& p=profiles[static_cast<unsigned>(biome)];
    return {scaled(t.food,p.food),scaled(t.wood,p.wood),
            scaled(t.water,p.water),scaled(t.stone,p.stone)};
}
// Stable five-cell patches create coherent local deposits rather than
// independent ore loot rolls. One dominant mineral per cell is a compact
// first candidate; actual amounts vary with elevation/moisture and seed.
inline Mineral select(terrain_probe::Biome biome,unsigned roll) noexcept {
    using B=terrain_probe::Biome;using M=Mineral;
    if(biome==B::lowland) return roll<35?M::clay:roll<43?M::coal:M::none;
    if(biome==B::highland) {
        if(roll<22) return M::iron;
        if(roll<39) return M::copper;
        if(roll<48) return M::tin;
        if(roll<56) return M::coal;
        if(roll<61) return M::silver;
        if(roll<64) return M::gold;
        if(roll<66) return M::gem;
        return M::none;
    }
    if(biome==B::dryland) return roll<12?M::copper:roll<20?M::iron:roll<23?M::gem:M::none;
    return roll<10?M::clay:roll<15?M::coal:roll<19?M::copper:M::none;
}
#if defined(PG_ADVANCED_GEOLOGY_LAB_PROBE) || defined(PG_LAB_PLANET_ENDOWMENT_EXPERIMENT)
// Provisional patch-scale endowments, not real geological survey rates.
// Fill only formerly empty cells; keep all legacy deposits unchanged.
inline Mineral advanced_select(terrain_probe::Biome biome,unsigned roll) noexcept {
    using B=terrain_probe::Biome;using M=Mineral;
    if(biome==B::lowland)return roll<12?M::petroleum:roll<20?M::natural_gas:M::none;
    if(biome==B::dryland)return roll<8?M::petroleum:roll<15?M::natural_gas:
        roll<22?M::lithium:M::none;
    if(biome==B::highland)return roll<7?M::uranium:roll<14?M::rare_earths:
        roll<18?M::lithium:M::none;
    return roll<4?M::petroleum:roll<8?M::natural_gas:M::none;
}
#endif
inline unsigned richness(Mineral m) noexcept {
    switch(m) {
        case Mineral::clay:return 100;
        case Mineral::iron:case Mineral::coal:return 80;
        case Mineral::copper:case Mineral::tin:return 55;
        case Mineral::silver:case Mineral::gold:return 20;
        case Mineral::gem:return 10;
#if defined(PG_ADVANCED_GEOLOGY_LAB_PROBE) || defined(PG_LAB_PLANET_ENDOWMENT_EXPERIMENT)
        case Mineral::petroleum:return 240;
        case Mineral::natural_gas:return 200;
        case Mineral::uranium:return 35;
        case Mineral::lithium:return 60;
        case Mineral::rare_earths:return 45;
#endif
        default:return 0;
    }
}
inline void generate(State& out,const terrain_probe::State& terrain,std::uint64_t seed) noexcept {
    constexpr unsigned patch=5;
    for(unsigned y=0;y<height;++y) for(unsigned x=0;x<width;++x) {
        const auto i=y*width+x;
        // Domain separation: deposit generation does not alter live RNG.
        const auto block=(y/patch)*((width+patch-1)/patch)+x/patch;
        Rng seam{seed^0x4d494e4552414c31ULL^std::uint64_t(block)};
        std::uint32_t roll{};seam.bounded(100,roll);
        auto mineral=select(terrain.cells[i].biome,roll);
#if defined(PG_ADVANCED_GEOLOGY_LAB_PROBE) || defined(PG_LAB_PLANET_ENDOWMENT_EXPERIMENT)
        if(mineral==Mineral::none){
            Rng advanced{seed^UINT64_C(0x47454f4c4f475932)^std::uint64_t(block)};
            std::uint32_t deposit_roll{};advanced.bounded(100,deposit_roll);
            mineral=advanced_select(terrain.cells[i].biome,deposit_roll);
        }
#endif
        Rng grade{seed^0x47524144454d494eULL^std::uint64_t(i)};
        std::uint32_t amount{};const auto limit=richness(mineral);
        if(limit) grade.bounded(limit,amount);
        out.deposits[i]={static_cast<std::uint16_t>(limit?amount+1:0),mineral,0};
    }
}
inline bool valid(const State& s) noexcept {
    for(const auto& d:s.deposits) {
        if(static_cast<unsigned>(d.kind)>=static_cast<unsigned>(Mineral::count)||
           d.discovered>1||d.remaining>richness(d.kind)||
           (d.kind==Mineral::none&&d.discovered)) return false;
#ifdef PG_LAB_PLANET_ENDOWMENT_EXPERIMENT
        if(d.survey_progress>survey_ticks||bool(d.discovered)!=(d.survey_progress==survey_ticks&&basic_survey_kind(d.kind)))return false;
        if(d.mine_progress>mine_build_ticks+1||d.ore_bin>mine_bin_capacity||
           d.mine_tool>8||d.mined_total!=unsigned(d.ore_bin)+d.stored_ore||
           unsigned(d.mined_total)+d.remaining>richness(d.kind)||
           (d.mine_progress&&!d.discovered)||
           (d.mine_progress<=mine_build_ticks&&(d.mined_total||d.mine_tool))||
           (unsigned(d.mined_total)+d.mine_tool)%8||
           bool(d.store_tile)!=bool(d.store_progress)||
           d.store_progress>ore_store_build_ticks+1||d.stored_ore>ore_store_capacity||
           (d.store_progress<=ore_store_build_ticks&&d.stored_ore)||
           (d.store_tile&&(!d.mined_total||d.mine_progress<=mine_build_ticks)))return false;
        if(d.store_tile){
            const unsigned source=static_cast<unsigned>(&d-s.deposits.data()),dest=d.store_tile-1;
            if(!adjacent(source,dest)||s.deposits[dest].mine_progress)return false;
            for(auto other:neighbors(dest))if(other<cell_count&&other!=source&&
                s.deposits[other].store_tile==d.store_tile)return false;
        }
#endif
    }
    return true;
}
#if defined(PG_ADVANCED_GEOLOGY_LAB_PROBE) || defined(PG_LAB_PLANET_ENDOWMENT_EXPERIMENT)
// Transfer only discovered, matching stock into an actual bounded inventory.
// The caller owns prospecting/access, extraction work and operating costs.
// No regeneration, rounding loss or output on a failed transaction.
inline unsigned extract(Deposit& source,Mineral kind,unsigned requested,
                        std::uint16_t& inventory,std::uint16_t capacity) noexcept {
    if(!source.discovered||source.kind!=kind||kind==Mineral::none||
       unsigned(kind)>=unsigned(Mineral::count)||source.remaining>richness(kind)||
       inventory>capacity||&inventory==&source.remaining)return 0;
    const auto n=std::min({requested,unsigned(source.remaining),unsigned(capacity-inventory)});
    source.remaining=static_cast<std::uint16_t>(source.remaining-n);
    inventory=static_cast<std::uint16_t>(inventory+n);
    return n;
}
#endif
// Deliberately explicit creation-only hook. Never run on a loaded world,
// and never call as a seasonal renewal or after resource depletion.
inline void initialize_stocks(World& w,const terrain_probe::State& terrain) noexcept {
    for(std::size_t i=0;i<w.tiles.size();++i)
        w.tiles[i]=stock_for(w.tiles[i],terrain.cells[i].biome);
}
}
