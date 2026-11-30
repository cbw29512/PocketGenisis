#pragma once
// Included inside wildlife::budget, after the shared allocation primitive.
// Prioritize immediate physiological deficits, then ordinary maintenance,
// then rebuilding reserves. Every tier uses the same proportional allocator.
inline Shares allocate_condition(const Shares& request,const Shares& maintenance,
                                 const Shares& urgent,unsigned available,
                                 unsigned phase) noexcept {
    Shares result{};
    for(unsigned tier=0;tier<3;++tier){
        Shares need{};
        for(std::size_t k=0;k<species_count;++k){
            const unsigned target=tier==0?urgent[k]:tier==1?maintenance[k]:request[k];
            const unsigned bounded=std::min(target,request[k]);
            need[k]=bounded>result[k]?bounded-result[k]:0;
        }
        const auto share=allocate(need,available,phase);
        for(std::size_t k=0;k<species_count;++k){
            result[k]+=share[k];available-=share[k];
        }
        if(!available)break;
    }
    return result;
}
