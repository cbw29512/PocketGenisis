#pragma once
#include "relationships.hpp"
namespace genesis::relationships {
// Resolve both living and archived ancestors. Legacy worlds have a bounded
// resident history; external archive must provide an equivalent lookup.
inline const Citizen* person(const World& w,std::uint64_t id) noexcept {
    if(id==1||id==2)return &w.founders[id-1];
    if(id<3)return nullptr;
    for(std::size_t i=0;i<std::min(w.descendant_count,w.descendants.size());++i)
        if(w.descendants[i].id==id)return &w.descendants[i];
    for(std::size_t i=0;i<std::min(w.archive_count,w.archive.size());++i)
        if(w.archive[i].citizen.id==id)return &w.archive[i].citizen;
    return nullptr;
}
inline bool ancestors(const World& w,const Citizen& c,std::array<std::uint64_t,6>& ids) noexcept {
    ids={};
    if(c.id<=2)return c.id&& !c.parent1&&!c.parent2;
    ids[0]=c.parent1;ids[1]=c.parent2;
    if(!ids[0]||ids[0]>=ids[1]||ids[1]>=c.id)return false;
    for(unsigned i=0;i<2;++i){
        const auto* p=person(w,ids[i]);if(!p)return false;
        if(p->id>2&&(!p->parent1||p->parent1>=p->parent2||p->parent2>=p->id))return false;
        ids[2+i*2]=p->parent1;ids[3+i*2]=p->parent2;
        if(p->id>2&&(!person(w,p->parent1)||!person(w,p->parent2)))return false;
    }
    return true;
}
// Exclude parents, siblings/half-siblings, grandparents, aunts/uncles and
// first cousins; this intentionally does not change existing gestations.
inline bool romance_allowed(const World& w,const Citizen& a,const Citizen& b) noexcept {
    if(a.id==b.id||!adult(a,w.tick)||!adult(b,w.tick))return false;
    if(a.id<=2||b.id<=2)return (a.id==1&&b.id==2)||(a.id==2&&b.id==1);
    std::array<std::uint64_t,6> aa{},bb{};
    if(!ancestors(w,a,aa)||!ancestors(w,b,bb))return false;
    for(auto x:aa)if(x){
        if(x==b.id)return false;
        for(auto y:bb)if(x==y)return false;
    }
    for(auto y:bb)if(y==a.id)return false;
    return true;
}
}
