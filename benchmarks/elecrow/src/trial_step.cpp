#include "../trial_engine.hpp"
namespace genesis::observer::trial {
bool step(integrated::Simulation& simulation,std::uint64_t cadence) noexcept {
    return simulation.step(cadence);
}
bool audit(const integrated::Simulation& simulation) noexcept {
    return integrated::valid(simulation.state());
}
}
