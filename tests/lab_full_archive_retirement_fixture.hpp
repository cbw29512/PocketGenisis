#pragma once
// Synthetic capacity fixture; included only by the full archive retirement test.
static std::unique_ptr<integrated::State> death_fixture(std::uint64_t seed,
                                                        std::uint64_t cadence,
                                                        std::size_t deaths) {
    auto source=std::make_unique<integrated::Simulation>();
    check(source->create(seed)&&source->configure_cadence(cadence),
          "retirement fixture founding or cadence failed");
    auto state=std::make_unique<integrated::State>(source->state());
    auto& world=state->world;
    for(std::uint64_t year=1;year<=18;++year) {
        world.tick=(year-1)*ticks_per_year+1;
        exceptional::Event event{};
        check(exceptional::advance(world,state->falls,event),"annual event scheduling failed");
        world.tick=state->falls.scheduled.tick;
        check(exceptional::advance(world,state->falls,event),"annual event execution failed");
    }
    world.tick=18*ticks_per_year+1;
    exceptional::Event current{};
    check(exceptional::advance(world,state->falls,current),"year-19 event scheduling failed");
    check(exceptional::valid(state->falls,world.tick),"year-19 event state invalid");
    world.descendant_count=0;
    world.archive_count=deaths;
    world.next_citizen_id=3+deaths;
    // This is a synthetic capacity fixture, not a demographic simulation.
    // Founder-born minors cannot die in the sanctuary; use adult deaths
    // on a reachable land tile outside it and retain the real validators.
    const auto& sanctuary=state->garden.sanctuary;
    int exit_x=-1,exit_y=-1;
    for(unsigned d=0;d<4;++d) {
        const int x=int(sanctuary.x)+garden::exit_dx[d];
        const int y=int(sanctuary.y)+garden::exit_dy[d];
        if(land_walkable(world,x,y)){exit_x=x;exit_y=y;break;}
    }
    check(exit_x>=0&&exit_y>=0,"retirement fixture has no legal Garden exit");
    for(std::size_t i=0;i<deaths;++i) {
        Citizen citizen{};
        citizen.id=3+i;citizen.parent1=1;citizen.parent2=2;
        citizen.birth_tick=1;
        citizen.x=static_cast<std::uint16_t>(exit_x);
        citizen.y=static_cast<std::uint16_t>(exit_y);
        citizen.health=0;citizen.thirst=100;citizen.lifespan_years=70;
        citizen.action=Action::idle;citizen.birth_outcome=BirthOutcome::normal;
        // Exercise both the first segment and the final partial retirement.
        if(i==0||i==903) {
            citizen.carried={world.tick+1,1,1};
            ++world.supplies.gathered_food;++world.supplies.gathered_water;
        }
        world.archive[i]={citizen,world.tick,DeathCause::dehydration};
    }
    state->knowledge.seen_archive=static_cast<std::uint32_t>(deaths);
    check(garden::complete_integrated_tick(world,state->garden),
          "Garden could not reconcile resident death history");
    check(valid_population(world),"synthetic resident population validation failed");
    check(garden::valid_for_world(world,state->garden),"synthetic Garden validation failed");
    check(discovery::records_valid(world,state->knowledge),"synthetic research archive validation failed");
    check(discovery::founder_archive_valid(state->knowledge),"synthetic founder archive validation failed");
    check(exceptional::valid(state->falls,world.tick),"synthetic annual-event validation failed");
    check(integrated::valid(*state),"synthetic resident death history is invalid");
    return state;
}

