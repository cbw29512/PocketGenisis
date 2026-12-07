#include "../core/regional_weather.hpp"
#include <cassert>
#include <cstddef>
#include <limits>

int main(){
    using namespace genesis;
    using namespace genesis::regional_weather;
    static_assert(region(0)==0);
    static_assert(region(width*height-1)==columns*rows-1);
    static_assert(region(width*height)==columns*rows);
    static_assert(region(std::numeric_limits<std::size_t>::max())==columns*rows);
    for(unsigned season=0;season<4;++season){
        const unsigned drought=season==1?15:5;
        for(unsigned roll=0;roll<=100;++roll){
            const auto old=roll<drought?Kind::drought:roll<drought+20?Kind::dry:
                           roll>=80?Kind::rain:Kind::normal;
            assert(classify(roll,season)==old);
        }
    }
    Cache cache{42};
    const auto first=cache.at(0,0);
    assert(static_cast<unsigned>(first)<=static_cast<unsigned>(Kind::rain));
    // Invalid input must return the documented neutral fallback and must not
    // index past the fixed 60-region cache.
    assert(cache.at(0,width*height)==Kind::normal);
    assert(cache.at(0,std::numeric_limits<std::size_t>::max())==Kind::normal);
    assert(cache.at(0,0)==first);
}
