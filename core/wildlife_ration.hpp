#pragma once
// Included inside the budget namespace after the shared weights.
// Work in quarter resource units. A partially fed group receives credit
// for actual intake instead of discarding fractional animal equivalents.
inline unsigned ration_loss(unsigned n,std::size_t k,unsigned food,unsigned water,
                            std::uint64_t tick,std::size_t tile) noexcept {
    const unsigned required=n*weights[k];
    const unsigned supplied=std::min(required,4u*std::min(food,water));
    const unsigned deficit=required-supplied;
    const unsigned denominator=8u*weights[k];
    const unsigned phase=unsigned((tick/600+tile+k)%denominator);
    return deficit/denominator+unsigned(phase<deficit%denominator);
}
