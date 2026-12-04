#include "../tools/lab_full_profile.hpp"
#include "../tools/lab_building_evidence.hpp"
#include <filesystem>
#include <chrono>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

using namespace genesis;
using namespace genesis::lab;

static unsigned columns(const std::string& line) {
    unsigned count=1;
    for(const char ch:line)count+=ch==',';
    return count;
}
static void check(bool ok,const char* message) {
    if(!ok)throw std::runtime_error(message);
}

int main() {
    const auto directory=std::filesystem::temp_directory_path()/
        ("pg-building-evidence-"+std::to_string(
            std::chrono::steady_clock::now().time_since_epoch().count()));
    try {
        std::filesystem::remove_all(directory);
        std::filesystem::create_directories(directory);
        auto state=std::make_unique<integrated::State>();
        state->world.tick=100;
        auto& campfire=state->sites.sites[0];
        campfire.stage=construction::Stage::complete;
        campfire.tile=18;
        campfire.work=construction::blueprints[construction::campfire].work;
        campfire.started=70;
        campfire.finished=90;
        campfire.last_work=90;
        auto& hut=state->sites.sites[1];
        hut.stage=construction::Stage::complete;
        hut.tile=17;
        hut.work=construction::blueprints[construction::hut].work;
        hut.started=80;
        hut.finished=99;
        hut.last_work=99;
        const auto prefix=(directory/"seed-1").string();
        {
            BuildingEvidence evidence(prefix,*state);
            evidence.snapshot(*state);
        }
        std::ifstream samples(prefix+".building-samples.csv");
        std::string header,row;
        check(bool(std::getline(samples,header)),"building sample header exists");
        check(bool(std::getline(samples,row)),"completed campfire sample exists");
        check(columns(header)==24&&columns(row)==24,
              "building sample schema has a stable 24-column shape");
        std::string hut_row;
        check(bool(std::getline(samples,hut_row)),"completed hut sample exists");
        check(columns(hut_row)==24&&hut_row.find("80")!=std::string::npos&&
              hut_row.find("Shelter")!=std::string::npos,
              "hut sample contains actual identity and catalog type");
        std::ifstream counts(prefix+".building-counts.csv");
        check(bool(std::getline(counts,header))&&columns(header)==2,
              "building count snapshot header exists");
        check(bool(std::getline(counts,row))&&row=="100,2",
              "building count records the exact number of non-empty sites");
        std::ifstream events(prefix+".buildings.csv");
        check(bool(std::getline(events,header))&&columns(header)==16,
              "building event schema has a stable 16-column shape");
        check(!std::getline(events,row),"no construction event is fabricated by a snapshot");
        std::filesystem::remove_all(directory);
        std::cout<<"PASS building evidence CSV schemas and snapshot-only behavior\n";
        return 0;
    } catch(const std::exception& error) {
        std::filesystem::remove_all(directory);
        std::cerr<<"FAIL "<<error.what()<<'\n';
        return 1;
    }
}
