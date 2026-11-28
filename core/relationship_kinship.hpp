#pragma once
#include "relationships.hpp"
namespace genesis::relationships {
// Fictional two-founder world: ancestry is biography, not an eligibility
// filter. Preserve the existing founder-pair boundary, adult-only consent
// and distinct identity. No genetic penalties or additional founders.
inline bool romance_allowed(const World& w,const Citizen& a,const Citizen& b) noexcept {
    if(a.id==b.id||!adult(a,w.tick)||!adult(b,w.tick))return false;
    if(a.id<=2||b.id<=2)return (a.id==1&&b.id==2)||(a.id==2&&b.id==1);
    return true;
}
}
