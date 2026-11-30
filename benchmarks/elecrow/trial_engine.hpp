#pragma once
#include "../../core/integrated_world.hpp"
// Compile creation and stepping independently from the LCD/serial code.
// One authoritative Simulation instance; these are not separate engines.
namespace genesis::observer::trial {
integrated::Simulation* create(std::uint64_t seed);
bool step(integrated::Simulation& simulation,std::uint64_t cadence) noexcept;
bool audit(const integrated::Simulation& simulation) noexcept;
}
