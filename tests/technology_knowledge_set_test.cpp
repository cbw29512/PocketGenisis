#include "../core/technology_knowledge_set.hpp"
#include <iostream>
#include <stdexcept>
using genesis::technology_knowledge::Set;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try {
        using Knowledge=Set<1501>;
        static_assert(Knowledge::words==24);
        auto known=Knowledge::bit(0)|Knowledge::bit(16)|Knowledge::bit(64)|Knowledge::bit(1500);
        const auto need=Knowledge::bit(16)|Knowledge::bit(1500);
        check(known.valid()&&(known&need)==need,"cross-word prerequisites");
        check(!(known&Knowledge::bit(63))&&!(known&Knowledge::bit(1499)),"no aliasing");
        check(!Knowledge::bit(1501)&&!Knowledge::bit(65535),"unknown ID rejected");
        known=known&~Knowledge::bit(64);
        check(!(known&Knowledge::bit(64))&&(known&need)==need,"loss preserves unrelated knowledge");
        known.data.back()|=UINT64_C(1)<<63;
        check(!known.valid(),"unregistered padding rejected");
        constexpr auto registered=Set<156>::registered();
        static_assert(registered.valid()&&bool(registered&Set<156>::bit(155)));
        std::cout<<"PASS word-scalable knowledge, prerequisite admission, loss and padding\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
