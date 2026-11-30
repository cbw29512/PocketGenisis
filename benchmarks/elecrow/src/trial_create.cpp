#include "../trial_engine.hpp"
#include <memory>
#include <stdexcept>
namespace genesis::observer::trial {
integrated::Simulation* create(std::uint64_t seed){
    auto simulation=std::make_unique<integrated::Simulation>();
    if(!simulation->create(seed))throw std::runtime_error("World admission failed");
    return simulation.release();
}
}
