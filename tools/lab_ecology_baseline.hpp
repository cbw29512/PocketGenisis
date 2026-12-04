#pragma once
#include <cstdint>
#include <limits>
#include <initializer_list>
namespace genesis::lab::ecology_evidence {
inline bool add(std::uint64_t a,std::uint64_t b,std::uint64_t& out) noexcept {
    if(b>std::numeric_limits<std::uint64_t>::max()-a)return false;
    out=a+b;return true;
}
inline bool rooted_initial(std::uint64_t stock,std::uint64_t grown,
        std::uint64_t eaten,std::uint64_t cleared,std::uint64_t& initial) noexcept {
    std::uint64_t total{};
    if(!add(stock,eaten,total)||!add(total,cleared,total)||grown>total)return false;
    initial=total-grown;return true;
}
inline bool rooted_valid(std::uint64_t initial,std::uint64_t stock,std::uint64_t grown,
        std::uint64_t eaten,std::uint64_t cleared) noexcept {
    std::uint64_t left{},right{},partial{};
    return add(initial,grown,left)&&add(stock,eaten,partial)&&
           add(partial,cleared,right)&&left==right;
}
inline bool ensure_rooted_baseline(bool& initialized,std::uint64_t& initial,
        std::uint64_t stock,std::uint64_t grown,std::uint64_t eaten,std::uint64_t cleared) noexcept {
    if(!initialized){
        if(!rooted_initial(stock,grown,eaten,cleared,initial))return false;
        initialized=true;
    }
    return rooted_valid(initial,stock,grown,eaten,cleared);
}
inline bool population_initial(std::uint64_t living,std::uint64_t births,
        std::uint64_t deaths,std::uint64_t captured,std::uint64_t& initial) noexcept {
    std::uint64_t total{},partial{};
    if(!add(living,deaths,partial)||!add(partial,captured,total)||births>total)return false;
    initial=total-births;return true;
}
inline bool population_valid(std::uint64_t initial,std::uint64_t living,
        std::uint64_t births,std::uint64_t deaths,std::uint64_t captured) noexcept {
    std::uint64_t left{},right{},partial{};
    return add(initial,births,left)&&add(living,deaths,partial)&&
           add(partial,captured,right)&&left==right;
}
inline bool ensure_population_baseline(bool initialized,std::uint64_t& initial,
        std::uint64_t living,std::uint64_t births,std::uint64_t deaths,std::uint64_t captured) noexcept {
    if(!initialized&&!population_initial(living,births,deaths,captured,initial))return false;
    return population_valid(initial,living,births,deaths,captured);
}
inline bool wildlife_deaths(std::uint64_t predation,std::uint64_t hunted,
        std::uint64_t displaced,std::uint64_t food,std::uint64_t water,
        std::uint64_t both,std::uint64_t unclassified,std::uint64_t& deaths) noexcept {
    std::uint64_t total=predation,tmp{};
    for(const auto n:{hunted,displaced,food,water,both,unclassified}){
        if(!add(total,n,tmp))return false;
        total=tmp;
    }
    deaths=total;return true;
}
}
