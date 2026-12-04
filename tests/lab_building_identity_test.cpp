#include "../tools/lab_full_profile.hpp"
#include "../tools/lab_building_identity.hpp"
#include <iostream>
#include <memory>
#include <string>
#include <stdexcept>

using namespace genesis;
using namespace genesis::lab;

static void check(bool ok,const char* message) {
    if(!ok)throw std::runtime_error(message);
}

int main() {
    try {
        auto state=std::make_unique<integrated::State>();
        state->world.tick=100;
        auto& campfire=state->sites.sites[0];
        campfire.stage=construction::Stage::building;
        campfire.tile=17;
        campfire.work=7;
        campfire.started=80;
        campfire.last_work=100;

        auto& shelter=state->sites.sites[1];
        shelter.stage=construction::Stage::complete;
        shelter.tile=18;
        shelter.work=construction::blueprints[construction::hut].work;
        shelter.started=90;
        shelter.finished=99;
        shelter.last_work=99;

        check(valid_building_identities(*state),"distinct live sites have valid immutable start-tick identities");
        check(building_site_for_event(*state,{construction::EventKind::started,
              static_cast<std::uint8_t>(construction::campfire),17,1})==0,
              "construction event resolves to its unique site");
        check(building_site_for_event(*state,{construction::EventKind::completed,
              static_cast<std::uint8_t>(construction::hut),18,1})==1,
              "completion event resolves to its unique site");
        check(building_site_for_event(*state,{construction::EventKind::started,
              static_cast<std::uint8_t>(construction::store),19,1})==-1,
              "unmatched events do not invent a building");
        check(std::string(building_stage_name(campfire.stage))=="building",
              "building stage is exposed");
        check(std::string(building_event_name(construction::EventKind::resumed))=="resumed",
              "resume event is exposed");

        // The local identity is Site.started. Progress and lifecycle transitions
        // must not replace it with the current tick or a recyclable array slot.
        const auto identity=campfire.started;
        campfire.stage=construction::Stage::complete;
        campfire.work=construction::blueprints[construction::campfire].work;
        campfire.finished=101;
        campfire.last_work=101;
        state->world.tick=101;
        check(valid_building_identities(*state)&&campfire.started==identity,
              "completion retains original building identity");

        campfire.stage=construction::Stage::abandoned;
        campfire.work=9;
        campfire.finished=102;
        campfire.last_work=101;
        state->world.tick=102;
        check(valid_building_identities(*state)&&campfire.started==identity,
              "abandonment retains original project identity");

        campfire.stage=construction::Stage::building;
        campfire.finished=0;
        campfire.last_work=103;
        state->world.tick=103;
        check(valid_building_identities(*state)&&campfire.started==identity,
              "resumption retains original building identity");

        shelter.started=identity;
        check(!valid_building_identities(*state),"duplicate start ticks are rejected");
        shelter.started=90;
        shelter.work=1;
        check(!valid_building_identities(*state),"completed buildings require completed work");
        shelter.work=construction::blueprints[construction::hut].work;
        shelter.finished=0;
        check(!valid_building_identities(*state),"completed buildings require a completion tick");

        std::cout<<"PASS stable building identity, event resolution and lifecycle invariants\n";
        return 0;
    } catch(const std::exception& error) {
        std::cerr<<"FAIL "<<error.what()<<'\n';
        return 1;
    }
}
