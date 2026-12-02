#include "../trial_engine.hpp"
namespace genesis::observer::trial {
bool step(integrated::Simulation& simulation,std::uint64_t cadence) noexcept {
    return world_step::step(simulation,cadence);
}
bool audit(const integrated::Simulation& simulation) noexcept {
    return integrated::valid(simulation.state());
}
}
