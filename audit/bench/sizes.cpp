#include "storage/integrated_checkpoint.hpp"
#include <cstdio>
using namespace genesis;
int main(){
 std::printf("sizeof(Citizen)=%zu sizeof(DeathRecord)=%zu sizeof(Pregnancy)=%zu sizeof(Tile)=%zu\n",sizeof(Citizen),sizeof(DeathRecord),sizeof(Pregnancy),sizeof(Tile));
 std::printf("sizeof(World)=%zu sizeof(integrated::State)=%zu sizeof(Simulation)=%zu\n",sizeof(World),sizeof(integrated::State),sizeof(integrated::Simulation));
 std::printf("descendants=%zu bytes archive=%zu bytes tiles=%zu bytes\n",sizeof(World::descendants),sizeof(World::archive),sizeof(World::tiles));
 std::printf("terrain=%zu wild=%zu fish=%zu drainage=%zu minerals=%zu farms=%zu\n",sizeof(integrated::State::terrain),sizeof(integrated::State::wild),sizeof(integrated::State::fish),sizeof(integrated::State::drainage),sizeof(integrated::State::minerals),sizeof(integrated::State::farms));
}
