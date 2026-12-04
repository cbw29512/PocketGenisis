#pragma once
#if defined(PG_WORLD_EVENT_SPECTRUM_PROBE) && !defined(PG_ANNUAL_WORLD_EVENT_PROBE)
#error "Spectrum fixture requires annual world rate contract"
#endif
#include "wildlife.hpp"
#include "hydrology.hpp"
#ifdef PG_AQUATIC_HABITAT_PROBE
#include "freshwater_habitat.hpp"
#endif
namespace genesis::freshwater {
// Aquatic habitat and shoreline harvest; water tiles remain impassable to Pixels.
inline constexpr unsigned fish_cap=8,forage_cap=32;
// Version 3 adds marine habitat, shoreline catch and strict saltwater separation.
inline constexpr std::uint16_t rules_version=3;
inline constexpr std::uint8_t no_habitat=0,freshwater_habitat=1,marine_habitat=2;
struct Cell {std::uint8_t habitat{},fish{},forage{};};
static_assert(sizeof(Cell)==3,"compact aquatic cells");
struct State {
    std::array<Cell,std::size_t(width)*height> cells{};
    std::uint64_t initial{},births{},deaths{},caught{},forage_initial{},forage_grown{},forage_eaten{},last_pulse{};
    std::uint64_t water_deaths{},food_deaths{},migrated{};
};
// Creation only: quantized terrain supplies the habitat, no live RNG.
template<class Terrain>
inline void initialize(State& s,const Terrain& terrain) noexcept {
    s=State{};
    for(std::size_t i=0;i<s.cells.size();++i) {
        const auto& t=terrain.cells[i];
        if(t.elevation>105||t.moisture<140) continue;
        auto& c=s.cells[i];
        c={freshwater_habitat,static_cast<std::uint8_t>(2+t.moisture%3),16};
        s.initial+=c.fish;s.forage_initial+=c.forage;
    }
}
// Connected aquatic profile: freshwater fish use mapped wet channels;
// marine fish use ocean water bodies with a separate forage budget.
inline void initialize(State& s,const World& w,const hydrology::State& network) noexcept {
    s=State{};
#ifdef PG_PHYSICAL_SURFACE_PROBE
    if(w.surface_rules&&w.surface_rules!=physical_surface_rules_id)return;
#endif
    for(std::size_t i=0;i<s.cells.size();++i) {
#ifdef PG_PHYSICAL_SURFACE_PROBE
        const auto surface=w.tiles[i].surface;
        // Marine fish have their own saltwater habitat and larger natural
        // stock. Saltwater never enters the human drinking-water inventory.
        if(w.surface_rules==physical_surface_rules_id&&surface==Surface::ocean) {
            if(!w.tiles[i].water_body_id)continue;
            const auto variation=static_cast<unsigned>(
                (w.seed+17u*static_cast<std::uint64_t>(i)+(i>>3))%3u);
            auto& c=s.cells[i];
            c={marine_habitat,static_cast<std::uint8_t>(6u+variation),
                 static_cast<std::uint8_t>(forage_cap)};
            s.initial+=c.fish;s.forage_initial+=c.forage;
            continue;
        }
#endif
        if(!hydrology::wet(network.cells[i]))continue;
#ifdef PG_PHYSICAL_SURFACE_PROBE
        if(w.surface_rules==physical_surface_rules_id&&
           ((surface!=Surface::river&&surface!=Surface::lake)||!w.tiles[i].water_body_id))continue;
#endif
        auto& c=s.cells[i];c.habitat=freshwater_habitat;c.forage=16;
        c.fish=static_cast<std::uint8_t>(std::min({4u,unsigned(w.tiles[i].water)/4,
                                   2u+unsigned(network.cells[i].runoff)%3}));
        s.initial+=c.fish;s.forage_initial+=c.forage;
    }
}
inline std::uint64_t population(const State& s) noexcept {
    std::uint64_t n=0;for(const auto& c:s.cells)n+=c.fish;return n;
}
inline bool valid(const State& s) noexcept {
    std::uint64_t forage=0;
    for(const auto& c:s.cells) {
        if(c.habitat>marine_habitat||c.fish>fish_cap||c.forage>forage_cap||
           (!c.habitat&&(c.fish||c.forage))) return false;
        forage+=c.forage;
    }
    return s.initial+s.births==population(s)+s.deaths+s.caught&&
           s.deaths==s.water_deaths+s.food_deaths&&
           s.forage_initial+s.forage_grown==forage+s.forage_eaten;
}
inline bool valid_for_world(const State& s,const World& w,
                           const hydrology::State& network) noexcept {
    if(!valid(s))return false;
#ifdef PG_PHYSICAL_SURFACE_PROBE
    if(w.surface_rules==0) {
        for(std::size_t i=0;i<s.cells.size();++i) {
            const auto expected=hydrology::wet(network.cells[i])?freshwater_habitat:no_habitat;
            if(s.cells[i].habitat!=expected)return false;
        }
        return true;
    }
    if(w.surface_rules!=physical_surface_rules_id)return false;
    for(std::size_t i=0;i<s.cells.size();++i) {
        const auto surface=w.tiles[i].surface;
        const auto expected=surface==Surface::ocean&&w.tiles[i].water_body_id?marine_habitat:
            (surface==Surface::river||surface==Surface::lake)&&w.tiles[i].water_body_id&&
             hydrology::wet(network.cells[i])?freshwater_habitat:no_habitat;
        if(s.cells[i].habitat!=expected)return false;
    }
#else
    (void)w;
    for(std::size_t i=0;i<s.cells.size();++i) {
        const auto expected=hydrology::wet(network.cells[i])?freshwater_habitat:no_habitat;
        if(s.cells[i].habitat!=expected)return false;
    }
#endif
    return true;
}
inline bool available(const State& s,std::size_t i) noexcept {
    return i<s.cells.size()&&s.cells[i].habitat&&s.cells[i].fish;
}
// Caller validates local actor eligibility. One fish gives one meal.
inline bool catch_one(State& s,std::size_t i) noexcept {
    if(!available(s,i)) return false;
    --s.cells[i].fish;++s.caught;return true;
}
// On physical maps fish inhabit river, lake and ocean tiles, where Pixels
// cannot stand. A land Pixel harvests one fish from an adjacent water tile.
// Legacy non-surface fixtures retain their original same-tile proxy.
inline bool available_from_shore([[maybe_unused]] const World& w,const State& s,std::size_t shore) noexcept {
    if(shore>=s.cells.size())return false;
#ifdef PG_PHYSICAL_SURFACE_PROBE
    if(w.surface_rules) {
        if(w.surface_rules!=physical_surface_rules_id)return false;
        const auto& bank=w.tiles[shore];
        if(bank.surface!=Surface::land||bank.water_body_id)return false;
        constexpr int dx[]={-1,1,0,0},dy[]={0,0,-1,1};
        const int x=static_cast<int>(shore%width),y=static_cast<int>(shore/width);
        for(unsigned d=0;d<4;++d) {
            const int nx=x+dx[d],ny=y+dy[d];
            if(nx<0||nx>=width||ny<0||ny>=height)continue;
            const auto water=static_cast<std::size_t>(ny)*width+static_cast<std::size_t>(nx);
            const auto surface=w.tiles[water].surface;
            if((surface==Surface::river||surface==Surface::lake||surface==Surface::ocean)&&
               w.tiles[water].water_body_id&&available(s,water))return true;
        }
        return false;
    }
#endif
    return available(s,shore);
}
inline bool catch_from_shore([[maybe_unused]] const World& w,State& s,std::size_t shore) noexcept {
    if(shore>=s.cells.size())return false;
#ifdef PG_PHYSICAL_SURFACE_PROBE
    if(w.surface_rules) {
        if(w.surface_rules!=physical_surface_rules_id)return false;
        const auto& bank=w.tiles[shore];
        if(bank.surface!=Surface::land||bank.water_body_id)return false;
        constexpr int dx[]={-1,1,0,0},dy[]={0,0,-1,1};
        const int x=static_cast<int>(shore%width),y=static_cast<int>(shore/width);
        std::size_t best=s.cells.size();
        unsigned best_stock=0;
        for(unsigned d=0;d<4;++d) {
            const int nx=x+dx[d],ny=y+dy[d];
            if(nx<0||nx>=width||ny<0||ny>=height)continue;
            const auto water=static_cast<std::size_t>(ny)*width+static_cast<std::size_t>(nx);
            const auto surface=w.tiles[water].surface;
            if((surface!=Surface::river&&surface!=Surface::lake&&surface!=Surface::ocean)||
               !w.tiles[water].water_body_id||!available(s,water))continue;
            const auto stock=unsigned(s.cells[water].fish);
            if(stock>best_stock){best=water;best_stock=stock;}
        }
        return best<s.cells.size()&&catch_one(s,best);
    }
#endif
    return catch_one(s,shore);
}
// Share the terrestrial migration pattern: alternating checkerboard
// origins, cardinal neighbors, strictly better local support, actual
// bounded transfer. No moving fish through dry land or creating fish.
inline unsigned water_support(const World& w,std::size_t i,
                              const hydrology::State* network=nullptr
#ifdef PG_AQUATIC_HABITAT_PROBE
                              ,const regional_weather::Cache* weather=nullptr
#endif
                              ) noexcept {
    if(i>=std::size_t(width)*height)return 0;
#ifdef PG_PHYSICAL_SURFACE_PROBE
    if(w.surface_rules) {
        if(w.surface_rules!=physical_surface_rules_id)return 0;
        const auto surface=w.tiles[i].surface;
        if(surface==Surface::ocean)return w.tiles[i].water_body_id?fish_cap:0;
        if(surface!=Surface::river&&surface!=Surface::lake)return 0;
    }
#endif
#ifdef PG_AQUATIC_HABITAT_PROBE
    if(network&&weather)return habitat::capacity(network->cells[i],weather->at(w.tick,i));
#else
    (void)network;
#endif
    return std::min<unsigned>(fish_cap,w.tiles[i].water/4);
}
inline unsigned support(const World& w,const State& s,std::size_t i,bool cold,
                        const hydrology::State* network=nullptr
#ifdef PG_AQUATIC_HABITAT_PROBE
                        ,const regional_weather::Cache* weather=nullptr
#endif
                        ) noexcept {
    const auto& c=s.cells[i];
    if(!c.habitat) return 0;
    const auto forage=unsigned(c.forage)*(cold?3u:1u);
    return std::min(water_support(w,i,network
#ifdef PG_AQUATIC_HABITAT_PROBE
                                  ,weather
#endif
                                  ),forage);
}
inline bool connected_habitat(const World& w,const hydrology::State& network,
                               std::size_t i,std::size_t j) noexcept {
    if(i>=w.tiles.size()||j>=w.tiles.size())return false;
#ifdef PG_PHYSICAL_SURFACE_PROBE
    if(w.surface_rules) {
        if(w.surface_rules!=physical_surface_rules_id)return false;
        const auto& a=w.tiles[i];const auto& b=w.tiles[j];
        const auto aquatic=[](Surface surface) noexcept {
            return surface==Surface::river||surface==Surface::lake||surface==Surface::ocean;
        };
        return aquatic(a.surface)&&aquatic(b.surface)&&a.water_body_id&&
               a.water_body_id==b.water_body_id;
    }
#endif
    return hydrology::connected(network,i,j);
}
inline void migrate(const World& w,State& s,bool cold,
                    const hydrology::State* network=nullptr) noexcept {
#ifdef PG_AQUATIC_HABITAT_PROBE
    const regional_weather::Cache weather{w.seed};
#endif
    const auto color=(w.tick/600)%2;
    for(std::size_t i=0;i<s.cells.size();++i) {
        auto& from=s.cells[i];
        const auto x=i%width,y=i/width;
        if(!from.habitat||!from.fish||(x+y)%2!=color) continue;
        const auto supported=support(w,s,i,cold,network
#ifdef PG_AQUATIC_HABITAT_PROBE
                                    ,&weather
#endif
                                    );
        // Threatened groups seek real refuge. Connected viable groups
        // may also recolonize an empty reach at breeding opportunities,
        // leaving a breeding-size source. No introduction from zero fish.
        const bool recolonize=network&&!cold&&
#ifdef PG_HABITAT_ECOLOGY_PROBE
                              (w.tick%3600==0||w.tick%3600==600)&&
#else
                              w.tick%3600==0&&
#endif
                              from.fish>=4&&from.fish<=supported;
#ifdef PG_HABITAT_ECOLOGY_PROBE
        const bool join=network&&from.fish==1&&from.fish<=supported;
#else
        constexpr bool join=false;
#endif
        if(from.fish<=supported&&!recolonize&&!join) continue;
        std::size_t best=i;unsigned room=0;
        const auto consider=[&](std::size_t j) noexcept {
            if(j>=s.cells.size())return;
            if(network&&!connected_habitat(w,*network,i,j)) return;
            if((recolonize&&s.cells[j].fish)||(join&&!s.cells[j].fish)) return;
            const auto limit=support(w,s,j,cold,network
#ifdef PG_AQUATIC_HABITAT_PROBE
                                    ,&weather
#endif
                                    );
            const auto occupied=unsigned(s.cells[j].fish);
            const auto free=limit>occupied?limit-occupied:0;
            if(free>room) {room=free;best=j;}
        };
        if(x) consider(i-1);
        if(x+1<width) consider(i+1);
        if(y) consider(i-width);
        if(y+1<height) consider(i+width);
        if(best==i||(recolonize&&room<2)) continue;
        const auto moved=recolonize?2u:join?1u:std::min(room,unsigned(from.fish)-supported);
        from.fish-=moved;s.cells[best].fish+=moved;s.migrated+=moved;
    }
}
inline void pulse(const World& w,State& s,bool balanced=false,
                  const hydrology::State* network=nullptr
#ifdef PG_WORLD_EVENT_SPECTRUM_PROBE
                  ,const annual_world::Rates* spectrum_rates=nullptr
#endif
                  ) noexcept {
    constexpr std::uint64_t feeding=600,breeding=3600;
    if(!w.tick||w.tick%feeding||w.tick<=s.last_pulse) return;
    s.last_pulse=w.tick;
    constexpr unsigned freshwater_rates[]{8,8,4,1};
    constexpr unsigned marine_rates[]{16,16,12,8};
    const bool cold=balanced&&season(w)==3;
    // Cold-season candidate: lower feeding demand, not free food.
    // One forage unit supports up to three fish per pulse in winter.
    const unsigned per_unit=cold?3u:1u;
    if(balanced) migrate(w,s,cold,network);
#ifdef PG_AQUATIC_HABITAT_PROBE
    const regional_weather::Cache weather{w.seed};
#endif
#ifdef PG_ANNUAL_WORLD_EVENT_PROBE
    // Recruitment modifiers are needed only on actual breeding pulses.
    const auto annual_birth_percent=!cold&&w.tick%breeding==0?
#ifdef PG_WORLD_EVENT_SPECTRUM_PROBE
        (spectrum_rates?spectrum_rates->fish_births:annual_policy::rates_at(w.seed,w.tick).fish_births):100u;
#else
        annual_policy::rates_at(w.seed,w.tick).fish_births:100u;
#endif
#endif
    for(std::size_t i=0;i<s.cells.size();++i) {
        auto& c=s.cells[i];if(!c.habitat) continue;
        // Freshwater habitat support uses the existing local water proxy; ocean
        // capacity is independent of the human drinking-water inventory.
        const auto supported=water_support(w,i,network
#ifdef PG_AQUATIC_HABITAT_PROBE
                                          ,&weather
#endif
                                          );
        bool marine=false;
#ifdef PG_PHYSICAL_SURFACE_PROBE
        marine=w.surface_rules==physical_surface_rules_id&&w.tiles[i].surface==Surface::ocean;
#endif
        const auto added=std::min<unsigned>(forage_cap-c.forage,supported>=3?
            (marine?marine_rates[season(w)]:freshwater_rates[season(w)]):0);
        c.forage+=added;s.forage_grown+=added;
        const auto wet=std::min(unsigned(c.fish),supported);
        const auto fed=std::min(wet,unsigned(c.forage)*per_unit);
        s.water_deaths+=c.fish-wet;s.food_deaths+=wet-fed;
        s.deaths+=c.fish-fed;c.fish=static_cast<std::uint8_t>(fed);
        const auto eaten=(fed+per_unit-1)/per_unit;
        c.forage-=eaten;s.forage_eaten+=eaten;
        // In the cold-season candidate breeding is dormant in winter.
        if(!cold&&w.tick%breeding==0) {
            auto requested=wildlife::offspring_request(fed,fish_cap);
#ifdef PG_ANNUAL_WORLD_EVENT_PROBE
            requested=std::min(fish_cap-fed,
                annual_world::recruitment(requested,annual_birth_percent,w.tick,i,wildlife::species_count));
#endif
            const auto born=std::min({requested,unsigned(c.forage),supported-fed});
            c.fish+=born;c.forage-=born;s.births+=born;s.forage_eaten+=born;
        }
    }
}
}
