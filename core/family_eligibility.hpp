#pragma once
#include "family_rules.hpp"
#include "resource_search.hpp"
#include "land_movement.hpp"
#include "population.hpp"

namespace genesis::family_rules {
enum class Rejection : std::uint8_t {
    none, age, health, hunger, thirst, fatigue, position,
    food_access, water_access, busy, no_partner, capacity, admission
};
inline const char* name(Rejection reason) noexcept {
    switch(reason){
    case Rejection::none:return "none";
    case Rejection::age:return "age";
    case Rejection::health:return "health";
    case Rejection::hunger:return "hunger";
    case Rejection::thirst:return "thirst";
    case Rejection::fatigue:return "fatigue";
    case Rejection::position:return "position";
    case Rejection::food_access:return "food_access";
    case Rejection::water_access:return "water_access";
    case Rejection::busy:return "busy";
    case Rejection::no_partner:return "no_partner";
    case Rejection::capacity:return "capacity";
    case Rejection::admission:return "admission";
    }
    return "invalid";
}
// Access is evidence of available stock, never a reservation or a grant.
// The existing reachability search excludes saltwater and isolated tiles.
inline bool accessible_stock(const World& w,const Citizen& c,bool water) noexcept {
    if(c.x>=width||c.y>=height)return false;
#ifdef PG_PORTABLE_SUPPLIES_PROBE
    if(water?c.carried.water>=minimum_carried:
       (c.carried.food>=minimum_carried&&c.carried.food_until>w.tick))return true;
#endif
    const auto tile=std::size_t(c.y)*width+c.x;
    const auto enough=[water](std::size_t,const Tile& t) noexcept {
        return (water?t.water:t.food)>=minimum_stock;
    };
    if(resource_accessible(w,tile)&&enough(tile,w.tiles[tile]))return true;
    return find_local_resource(w,c.x,c.y,enough,std::min(resource_radius,awareness_radius(c,w.tick))).found;
}
// The eligibility query needs existence, not either stock's exact tile.
// One bounded walk can establish both facts; use the same reachable search
// and stop only when both requirements are satisfied. No world mutation.
struct StockAccess {bool food{},water{};};
inline StockAccess stock_access(const World& w,const Citizen& c) noexcept {
    StockAccess result{};
    if(c.x>=width||c.y>=height)return result;
#ifdef PG_PORTABLE_SUPPLIES_PROBE
    result.food=c.carried.food>=minimum_carried&&c.carried.food_until>w.tick;
    result.water=c.carried.water>=minimum_carried;
#endif
    const auto inspect=[&](std::size_t,const Tile& t) noexcept {
        result.food=result.food||t.food>=minimum_stock;
        result.water=result.water||t.water>=minimum_stock;
        return result.food&&result.water;
    };
    const auto tile=std::size_t(c.y)*width+c.x;
    if(resource_accessible(w,tile))inspect(tile,w.tiles[tile]);
    if(!result.food||!result.water)
        (void)find_local_resource(w,c.x,c.y,inspect,
                                  std::min(resource_radius,awareness_radius(c,w.tick)));
    return result;
}
inline Rejection eligibility(const World& w,const Citizen& c) noexcept {
    if(c.birth_tick>w.tick||life_stage(c,w.tick)!=LifeStage::adult)return Rejection::age;
    if(c.health<minimum_health)return Rejection::health;
    if(c.hunger>maximum_need)return Rejection::hunger;
    if(c.thirst>maximum_need)return Rejection::thirst;
#ifdef PG_FATIGUE_PROBE
    if(c.action==Action::rest||c.fatigue>maximum_fatigue)return Rejection::fatigue;
#endif
    if(c.x>=width||c.y>=height||!resource_accessible(w,std::size_t(c.y)*width+c.x))
        return Rejection::position;
    const auto stock=stock_access(w,c);
    if(!stock.food)return Rejection::food_access;
    if(!stock.water)return Rejection::water_access;
    return Rejection::none;
}
// The same land-path query is used for meeting and seeking, so a nearby
// Pixel across impassable water does not qualify merely by map distance.
inline bool reachable(const World& w,const Citizen& a,const Citizen& b,int radius) noexcept {
    if(a.x==b.x&&a.y==b.y)return land_walkable(w,a.x,a.y);
    if(std::abs(int(a.x)-int(b.x))+std::abs(int(a.y)-int(b.y))>radius)return false;
    const auto target=std::size_t(b.y)*width+b.x;
    return find_local_resource(w,a.x,a.y,[target](std::size_t i,const Tile&) noexcept {
        return i==target;
    },radius).found;
}
}
