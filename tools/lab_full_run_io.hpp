#pragma once
#include "lab_full_profile.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "lab_food_stock_evidence.hpp"
#endif
#include "../storage/lab_full_host_archive_checkpoint.hpp"
#include "../storage/fat_file_io.hpp"
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <utility>
#include <sys/stat.h>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <vector>
#include <fcntl.h>
#include <unistd.h>
namespace genesis::lab::full_engine::run_storage {
namespace fs=std::filesystem;
using Meta=std::map<std::string,std::string>;
#ifndef PG_SOURCE_REV
#define PG_SOURCE_REV "unknown"
#endif
inline std::string source_revision(){return PG_SOURCE_REV;}
inline std::uint64_t number(const std::string& value,const char* name){
    if(value.empty()||value.find_first_not_of("0123456789")!=std::string::npos)
        throw std::runtime_error(std::string("invalid ")+name);
    return std::stoull(value);
}
inline Meta read_meta(const fs::path& path){
    if(!fs::is_regular_file(fs::symlink_status(path)))throw std::runtime_error("run metadata is not a regular file");
    std::ifstream in(path);if(!in)throw std::runtime_error("missing run metadata: "+path.string());
    Meta result;std::string line;
    while(std::getline(in,line)){
        const auto at=line.find('=');if(at==std::string::npos||!at)throw std::runtime_error("malformed run metadata");
        if(!result.emplace(line.substr(0,at),line.substr(at+1)).second)
            throw std::runtime_error("duplicate run metadata key");
    }
    if(!in.eof())throw std::runtime_error("run metadata read failed");
    return result;
}
inline std::uint64_t field(const Meta& m,const char* key){
    const auto at=m.find(key);if(at==m.end())throw std::runtime_error(std::string("missing metadata ")+key);
    return number(at->second,key);
}
inline void sync_directory(const fs::path& path){
    const int fd=::open(path.c_str(),O_RDONLY|O_DIRECTORY|O_CLOEXEC);
    if(fd<0)throw storage::io_error("open evidence directory");
    if(::fsync(fd)!=0){const int saved=errno;::close(fd);errno=saved;throw storage::io_error("sync evidence directory");}
    if(::close(fd)!=0)throw storage::io_error("close evidence directory");
}
inline void write_atomic(const fs::path& target,const std::string& content){
    const auto parent=target.parent_path();
    std::string pattern=(parent/("."+target.filename().string()+".tmp-XXXXXX")).string();
    std::vector<char> name(pattern.begin(),pattern.end());name.push_back('\0');
    int fd=::mkstemp(name.data());if(fd<0)throw storage::io_error("create evidence metadata");
    try{
        std::size_t offset=0;
        while(offset<content.size()){
            const auto n=::write(fd,content.data()+offset,content.size()-offset);
            if(n<0&&errno==EINTR)continue;
            if(n<=0)throw storage::io_error("write evidence metadata");
            offset+=static_cast<std::size_t>(n);
        }
        if(::fsync(fd)!=0)throw storage::io_error("sync evidence metadata");
        const int closed=::close(fd);fd=-1;
        if(closed!=0)throw storage::io_error("close evidence metadata");
        if(::rename(name.data(),target.c_str())!=0)throw storage::io_error("publish evidence metadata");
        sync_directory(parent);
    }catch(...){if(fd>=0)::close(fd);::unlink(name.data());throw;}
}
inline void immutable_text(const fs::path& path,const std::string& content){
    if(fs::exists(path)){
        if(!fs::is_regular_file(fs::symlink_status(path)))throw std::runtime_error("immutable metadata is not a regular file");
        std::ifstream in(path,std::ios::binary);std::ostringstream saved;saved<<in.rdbuf();
        if(!in||saved.str()!=content)throw std::runtime_error("immutable evidence metadata conflicts");
        return;
    }
    write_atomic(path,content);
}
// Immutable FAT VFS publication uses the shared exclusive file writer,
// flush and bounded readback. No temp-file rename or directory fsync.
inline void fat_immutable_text(const fs::path& path,const std::string& content){
    const storage::Bytes bytes(content.begin(),content.end());
    storage::FatFiles files(path.parent_path().string());
    const auto existing=files.read_path(path.string(),bytes.size());
    if(!existing.missing){
        if(existing.bytes!=bytes||!files.verify_path(path.string(),bytes))
            throw std::runtime_error("immutable FAT metadata conflicts");
        return;
    }
    files.write_path(path.string(),bytes,O_EXCL);
    if(!files.verify_path(path.string(),bytes))
        throw std::runtime_error("immutable FAT metadata readback mismatch");
}
inline void fat_sync_segment_files(const fs::path& directory){
    for(const auto& entry:fs::directory_iterator(directory)){
        if(!fs::is_regular_file(entry.symlink_status()))
            throw std::runtime_error("unexpected non-file in FAT evidence attempt");
        storage::Fd fd(::open(entry.path().c_str(),O_RDWR));
        if(fd.value<0)throw storage::io_error("open FAT evidence for sync");
        struct stat info{};
        if(::fstat(fd.value,&info)!=0)throw storage::io_error("stat FAT evidence");
        if(!S_ISREG(info.st_mode))throw std::runtime_error("FAT evidence output is not regular");
        if(::fsync(fd.value)!=0)throw storage::io_error("sync FAT evidence");
        fd.close_checked();
    }
}
inline void sync_segment_contents(const fs::path& directory){
    for(const auto& entry:fs::directory_iterator(directory)){
        if(!entry.is_regular_file())throw std::runtime_error("unexpected non-file in pending evidence segment");
        const int fd=::open(entry.path().c_str(),O_RDWR|O_CLOEXEC|O_NOFOLLOW);
        if(fd<0)throw storage::io_error("open evidence output for sync");
        struct stat info{};
        if(::fstat(fd,&info)!=0){const int saved=errno;::close(fd);errno=saved;throw storage::io_error("stat evidence output");}
        if(!S_ISREG(info.st_mode)){::close(fd);throw std::runtime_error("evidence output is not a regular file");}
        if(::fsync(fd)!=0){const int saved=errno;::close(fd);errno=saved;throw storage::io_error("sync evidence output");}
        if(::close(fd)!=0)throw storage::io_error("close evidence output");
    }
    sync_directory(directory);
}
inline void rename_synced(const fs::path& from,const fs::path& to){
    if(fs::exists(to))throw std::runtime_error("evidence segment destination already exists");
    if(::rename(from.c_str(),to.c_str())!=0)throw storage::io_error("publish evidence segment");
    sync_directory(to.parent_path());
}
inline void orphan(const fs::path& path){
    auto target=fs::path(path.string()+".orphaned");
    for(unsigned n=1;fs::exists(target);++n)target=fs::path(path.string()+".orphaned."+std::to_string(n));
    rename_synced(path,target);
}
inline std::string run_meta(std::uint64_t seed,std::uint64_t accepted,std::uint64_t cadence){
    const auto laws=world_step::persistable_laws(cadence);
    std::ostringstream out;
    out<<"schema=1\nrequested_seed="<<seed<<"\naccepted_seed="<<accepted
       <<"\ncadence="<<cadence<<"\nsource_revision="<<source_revision()
       <<"\nprofile_identity="<<storage::lab_full_archive_checkpoint::profile_identity()
       <<"\nrules_id="<<laws.id<<"\nmechanic_bits="<<laws.mechanic_bits
       <<"\nticks_per_year="<<ticks_per_year<<"\nmap_width="<<width<<"\nmap_height="<<height
       <<"\nactive_capacity="<<descendant_capacity<<"\nhistory_capacity="<<history_capacity<<"\n"
       <<
#ifdef PG_LAB_WATER_TREATMENT_EXPERIMENT
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
       "disease_roll_evidence_version=4\n";
    out<<"pollution_exposure_version="<<pollution_exposure::version<<"\n"
       <<"pollution_ledger_evidence_version="<<pollution::evidence_version<<"\n"
       <<"disease_episode_version="<<disease_episode_version<<"\n"
       <<"spectrum_impact_version="<<spectrum_impact::version<<"\n"
       <<"spectrum_rate_policy_version="<<event_spectrum::rules_version<<"\n"
       <<"disaster_personality_version="<<spectrum_disaster::personality_version<<"\n";
#else
       "disease_roll_evidence_version=3\n";
#endif
    out<<"water_treatment_version="<<water_treatment::version<<"\n";
#else
       "disease_roll_evidence_version=2\n";
#endif
 #if defined(PG_LAB_WORK_ACCIDENT_EXPERIMENT) || defined(PG_LAB_PREDATOR_RUNTIME_EXPERIMENT)
    out<<"injury_severity_evidence_version=1\n";
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
    out<<"recovery_runtime_version="<<injury::runtime::version<<"\n";
#endif
#endif
#ifdef PG_LAB_WORK_ACCIDENT_EXPERIMENT
    out<<"work_accident_version="<<work_accident::version<<"\n";
#ifdef PG_LAB_COMBINED_HAZARD_EXPERIMENT
    out<<"combined_hazard_version=1\n";
#ifdef PG_LAB_COMBINED_CONFLICT_EXPERIMENT
    out<<"combined_conflict_version=1\n";
#endif
#endif
#endif
#ifdef PG_LAB_CONFLICT_RUNTIME_EXPERIMENT
    namespace c=local_conflict::runtime;
    out<<"conflict_observation_version="<<local_conflict::observation::version<<"\n";
    out<<"conflict_runtime_version="<<c::version<<"\nconflict_interval="<<c::interval
       <<"\nconflict_gate_faces="<<c::rules.decisions.winning_faces
       <<"\nconflict_escalation_faces="<<c::rules.escalation_faces
       <<"\nconflict_max_damage="<<c::rules.maximum_damage<<"\n";
#endif
#ifdef PG_LAB_PREDATOR_RUNTIME_EXPERIMENT
    out<<"predator_runtime_version="<<hazards::runtime::version<<"\n";
#endif
#ifdef PG_LAB_SANCTUARY_RESOURCE_FIX
    out<<"sanctuary_resource_rules_version="<<sanctuary_resource_rules_version<<"\n";
#endif
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
    out<<"family_policy_version="<<family_rules::version
       <<"\nfamily_window_pulses="<<family_rules::opportunity_pulses
       <<"\nfamily_pulse_ticks="<<annual_family::interval
       <<"\nfamily_dice_faces="<<family_rules::dice_faces
       <<"\nfamily_meeting_radius="<<family_rules::meeting_radius
       <<"\nfamily_search_radius="<<family_rules::search_radius
       <<"\nfamily_resource_radius="<<family_rules::resource_radius
       <<"\nfamily_minimum_health="<<family_rules::minimum_health
       <<"\nfamily_maximum_need="<<family_rules::maximum_need
       <<"\nfamily_maximum_fatigue="<<family_rules::maximum_fatigue
       <<"\nfamily_minimum_stock="<<family_rules::minimum_stock
       <<"\nfamily_minimum_carried="<<family_rules::minimum_carried
       <<"\nfamily_minimum_drive_percent="<<family_rules::minimum_drive_chance
       <<"\nfamily_drive_span_percent="<<family_rules::drive_chance_span<<"\n";
#endif
#ifdef PG_LAB_PERSONALITY_PARENTHOOD_EXPERIMENT
    out<<"personality_law_version="<<personality_development::version
       <<"\nparenthood_policy_version="<<personality_development::parenthood::version<<"\n";
#endif
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    out<<"genesis_policy_version="<<garden::population_rules_version
       <<"\ngenesis_cohort_size="<<genesis_cohort_size<<"\ngenesis_initial_age="<<genesis_initial_age<<"\n";
#endif
#ifdef PG_LAB_CAREER_TIME_EXPERIMENT
    out<<"career_work_time_version="<<career::work_time::version<<"\n";
#ifdef PG_LAB_FARM_POSITION_EXPERIMENT
    out<<"farm_position_version="<<farm_responsibility::version<<"\n"
       <<"career_paid_rank_version="<<career::paid_rank_version<<"\n"
       <<"workplace_review_version="<<workplace_review::version<<"\n";
#endif
#endif
    #ifdef PG_LAB_DISEASE_INTRODUCTION_EXPERIMENT
    out<<"disease_introduction_version="<<disease_introduction::version
       <<"\ndisease_introduction_winning_faces="<<disease_introduction::winning_faces
       <<"\ndisease_introduction_total_faces="<<disease_introduction::faces
       <<"\ndisease_introduction_interval="<<disease_introduction::interval<<"\n";
    #endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    out<<"prospecting_evidence_version="<<prospecting::version<<"\n"
       <<"planet_endowment_version="<<terrain_resources::planet_endowment_version<<"\n"
       <<"ordinary_technology_modifier_version="<<probability::ordinary_runtime_version<<"\n"
       <<"material_batch_version="<<material_work::batch_version<<"\n"
       <<"material_demand_version="<<material_demand::version<<"\n"
       <<"service_demand_version="<<injury::medical::service_demand_version<<"\n"
       <<"research_demand_version="<<discovery::demand_version<<"\n"
       <<"teaching_work_version="<<discovery::teaching_work_version<<"\n"
       <<"soil_demand_version="<<manure::demand_version<<"\n"
       <<"field_logistics_demand_version="<<agriculture::logistics_demand_version<<"\n"
       <<"material_handoff_version="<<material_handoff::version<<"\n"
       <<"material_capacity_version=1\n"
       <<"raw_hide_slots="<<hides::slots<<"\n"
       <<"material_location_slots="<<hides::prepared_slots<<"\n"
       <<"clothing_work_version="<<clothing::version<<"\n"
       <<"cordage_work_version="<<cordage::version<<"\n"
       <<"manure_paid_work_version="<<manure::paid::version<<"\n"
       <<"enclosure_stock_version=1\n"
       <<"enclosure_count="<<construction::enclosure_count<<"\n"
       <<"manure_cargo_lifecycle_version="<<manure::cargo_lifecycle_version<<"\n"
       <<"manure_cargo_slots="<<manure::cargo::slots<<"\n"
       <<"construction_tool_audit_version=1\n"
       <<"food_site_evidence_version="<<food_work::site_evidence_version<<"\n"
       <<"food_stock_evidence_version="<<lab::food_stock_evidence_version<<"\n"
       <<"community_ration_evidence_version=1\n"
       <<"portable_food_delivery_version="<<food_work::portable_delivery_version<<"\n"
       <<"animal_tracking_version="<<food_work::animal_tracking_version<<"\n"
       <<"cooperative_hunting_version="<<cooperative_hunting::version<<"\n"
       <<"carrying_version="<<carrying::version<<"\n"
       <<"migration_routes_version="<<migration_routes::version<<"\n"
       <<"seasonal_observation_version="<<seasonal_observation::version<<"\n"
       <<"food_store_count="<<construction::store_count<<"\n"
       <<"unified_preservation_version="<<storage::batches::unified_preservation_version<<"\n"
       <<"cooking_effect_version="<<cooking::effect_version<<"\n"
       <<"food_council_version="<<food_council::version<<"\n"
       <<"military_mandate_version="<<food_council::mandate_version<<"\n"
       <<"military_equipment_version="<<military::equipment::version<<"\n"
       <<"equipment_production_evidence_version=2\n"
       <<"military_service_history_version="<<military::service_history::version<<"\n"
       <<"strategic_war_evidence_version="<<military::war::runtime::version<<"\n"
       <<"observer_map_evidence_version=1\n"
       <<"residence_evidence_version="<<housing::residence_evidence::version<<"\n"
       <<"guardianship_evidence_version="<<guardianship_evidence::version<<"\n"
       <<"polity_membership_version="<<polity::version<<"\n"
       <<"food_barter_version="<<food_barter::version<<"\n"
       <<"material_work_version="<<hides::runtime::version<<"\n";
#endif
    return out.str();
}
inline void verify_run_meta(const fs::path& path,std::uint64_t seed,std::uint64_t accepted,std::uint64_t cadence){
    const auto m=read_meta(path);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(field(m,"material_handoff_version")!=material_handoff::version)
        throw std::runtime_error("material handoff policy mismatch");
    if(field(m,"material_capacity_version")!=1||
       field(m,"raw_hide_slots")!=hides::slots||
       field(m,"material_location_slots")!=hides::prepared_slots)
        throw std::runtime_error("material capacity mismatch");
    if(field(m,"field_logistics_demand_version")!=agriculture::logistics_demand_version)
        throw std::runtime_error("field logistics demand policy mismatch");
    if(field(m,"soil_demand_version")!=manure::demand_version)
        throw std::runtime_error("soil demand policy mismatch");
    if(field(m,"teaching_work_version")!=discovery::teaching_work_version)
        throw std::runtime_error("teaching work policy mismatch");
    if(field(m,"research_demand_version")!=discovery::demand_version)
        throw std::runtime_error("research demand policy mismatch");
    if(field(m,"service_demand_version")!=injury::medical::service_demand_version)
        throw std::runtime_error("service demand policy mismatch");
    if(field(m,"material_demand_version")!=material_demand::version)
        throw std::runtime_error("material demand policy mismatch");
    if(field(m,"material_batch_version")!=material_work::batch_version)
        throw std::runtime_error("material batch policy mismatch");
    if(field(m,"clothing_work_version")!=clothing::version)
        throw std::runtime_error("clothing work policy mismatch");
    if(field(m,"cordage_work_version")!=cordage::version)
        throw std::runtime_error("cordage work policy mismatch");
    if(field(m,"manure_paid_work_version")!=manure::paid::version)
        throw std::runtime_error("manure paid work policy mismatch");
    if(field(m,"material_work_version")!=hides::runtime::version)
        throw std::runtime_error("material work policy mismatch");
    if(field(m,"food_barter_version")!=food_barter::version)
        throw std::runtime_error("food barter policy mismatch");
    if(field(m,"construction_tool_audit_version")!=1)
        throw std::runtime_error("construction tool evidence policy mismatch");
    if(field(m,"community_ration_evidence_version")!=1)
        throw std::runtime_error("community ration evidence policy mismatch");
    if(field(m,"residence_evidence_version")!=housing::residence_evidence::version)
        throw std::runtime_error("residence evidence version mismatch");
    if(field(m,"guardianship_evidence_version")!=guardianship_evidence::version)
        throw std::runtime_error("guardianship evidence version mismatch");
    if(field(m,"food_stock_evidence_version")!=lab::food_stock_evidence_version||
       field(m,"food_store_count")!=construction::store_count)
        throw std::runtime_error("food stock evidence policy mismatch");
    if(field(m,"prospecting_evidence_version")!=prospecting::version)
        throw std::runtime_error("prospecting evidence policy mismatch");
    if(field(m,"planet_endowment_version")!=terrain_resources::planet_endowment_version)
        throw std::runtime_error("planet endowment policy mismatch");
    if(field(m,"ordinary_technology_modifier_version")!=probability::ordinary_runtime_version)
        throw std::runtime_error("ordinary technology modifier policy mismatch");
    if(field(m,"cooking_effect_version")!=cooking::effect_version)
        throw std::runtime_error("cooking effect policy mismatch");
    if(field(m,"unified_preservation_version")!=storage::batches::unified_preservation_version)
        throw std::runtime_error("food preservation policy mismatch");
    if(field(m,"carrying_version")!=carrying::version)
        throw std::runtime_error("carrying policy mismatch");
    if(field(m,"migration_routes_version")!=migration_routes::version)
        throw std::runtime_error("migration routes policy mismatch");
    if(field(m,"seasonal_observation_version")!=seasonal_observation::version)
        throw std::runtime_error("seasonal observation policy mismatch");
    if(field(m,"cooperative_hunting_version")!=cooperative_hunting::version)
        throw std::runtime_error("cooperative hunting policy mismatch");
    if(field(m,"animal_tracking_version")!=food_work::animal_tracking_version)
        throw std::runtime_error("animal tracking policy mismatch");
    if(field(m,"portable_food_delivery_version")!=food_work::portable_delivery_version)
        throw std::runtime_error("portable food delivery policy mismatch");
    if(field(m,"food_site_evidence_version")!=food_work::site_evidence_version)
        throw std::runtime_error("food site evidence policy mismatch");
    if(field(m,"food_council_version")!=food_council::version)
        throw std::runtime_error("food council policy mismatch");
    if(field(m,"observer_map_evidence_version")!=1)
        throw std::runtime_error("observer map evidence policy mismatch");
    if(field(m,"strategic_war_evidence_version")!=military::war::runtime::version)
        throw std::runtime_error("strategic war evidence policy mismatch");
    if(field(m,"military_service_history_version")!=military::service_history::version)
        throw std::runtime_error("military service history version mismatch");
    if(field(m,"equipment_production_evidence_version")!=2)
        throw std::runtime_error("equipment production evidence mismatch");
    if(field(m,"military_equipment_version")!=military::equipment::version)
        throw std::runtime_error("military equipment policy mismatch");
    if(field(m,"military_mandate_version")!=food_council::mandate_version)
        throw std::runtime_error("military mandate policy mismatch");
    if(field(m,"polity_membership_version")!=polity::version)
        throw std::runtime_error("polity membership policy mismatch");
    if(field(m,"enclosure_stock_version")!=1||
       field(m,"enclosure_count")!=construction::enclosure_count)
        throw std::runtime_error("enclosure stock policy mismatch");
    if(field(m,"manure_cargo_slots")!=manure::cargo::slots)
        throw std::runtime_error("manure cargo capacity mismatch");
    if(field(m,"manure_cargo_lifecycle_version")!=manure::cargo_lifecycle_version)
        throw std::runtime_error("manure cargo lifecycle policy mismatch");
#else
    if(m.count("observer_map_evidence_version"))
        throw std::runtime_error("unexpected observer map evidence policy");
    if(m.count("material_handoff_version"))
        throw std::runtime_error("unexpected material handoff policy");
    if(m.count("material_capacity_version")||m.count("raw_hide_slots")||m.count("material_location_slots"))
        throw std::runtime_error("unexpected material capacity policy");
    if(m.count("material_batch_version"))throw std::runtime_error("unexpected material batch policy");
    if(m.count("clothing_work_version"))throw std::runtime_error("unexpected clothing work policy");
    if(m.count("cordage_work_version"))throw std::runtime_error("unexpected cordage work policy");
    if(m.count("manure_paid_work_version"))throw std::runtime_error("unexpected manure paid work policy");
    if(m.count("material_work_version"))throw std::runtime_error("unexpected material work policy");
    if(m.count("food_barter_version"))throw std::runtime_error("unexpected food barter policy");
    if(m.count("construction_tool_audit_version"))
        throw std::runtime_error("unexpected construction tool evidence policy");
    if(m.count("food_stock_evidence_version")||m.count("food_store_count"))
        throw std::runtime_error("unexpected food stock evidence policy");
    if(m.count("cooking_effect_version"))throw std::runtime_error("unexpected cooking effect policy");
    if(m.count("unified_preservation_version"))throw std::runtime_error("unexpected food preservation policy");
    if(m.count("food_site_evidence_version"))throw std::runtime_error("unexpected food site evidence policy");
    if(m.count("food_council_version")||m.count("polity_membership_version")||m.count("military_mandate_version")||m.count("military_equipment_version")||m.count("equipment_production_evidence_version"))
        throw std::runtime_error("unexpected food council policy");
    if(m.count("enclosure_stock_version")||m.count("enclosure_count"))
        throw std::runtime_error("unexpected enclosure policy");
    if(m.count("manure_cargo_slots"))throw std::runtime_error("unexpected manure cargo capacity");
    if(m.count("manure_cargo_lifecycle_version"))
        throw std::runtime_error("unexpected manure cargo lifecycle policy");
#endif
    if(field(m,"schema")!=1||field(m,"requested_seed")!=seed||field(m,"accepted_seed")!=accepted||
       field(m,"cadence")!=cadence||m.at("source_revision")!=source_revision()||
       field(m,"profile_identity")!=storage::lab_full_archive_checkpoint::profile_identity()||
       field(m,"ticks_per_year")!=ticks_per_year||field(m,"map_width")!=width||field(m,"map_height")!=height||
       field(m,"active_capacity")!=descendant_capacity||field(m,"history_capacity")!=history_capacity)
        throw std::runtime_error("run metadata does not match seed, cadence or compiled profile");
    #ifdef PG_LAB_DISEASE_INTRODUCTION_EXPERIMENT
    if(field(m,"disease_introduction_version")!=disease_introduction::version||
       field(m,"disease_introduction_winning_faces")!=disease_introduction::winning_faces||
       field(m,"disease_introduction_total_faces")!=disease_introduction::faces||
       field(m,"disease_introduction_interval")!=disease_introduction::interval)
        throw std::runtime_error("disease introduction policy mismatch");
    #endif
    const auto laws=world_step::persistable_laws(cadence);
#ifdef PG_LAB_CAREER_TIME_EXPERIMENT
    #ifdef PG_LAB_FARM_POSITION_EXPERIMENT
    if(field(m,"farm_position_version")!=farm_responsibility::version||
       field(m,"career_paid_rank_version")!=career::paid_rank_version||
       field(m,"workplace_review_version")!=workplace_review::version)
        throw std::runtime_error("workplace responsibility policy mismatch");
    #endif
    if(field(m,"career_work_time_version")!=career::work_time::version)
        throw std::runtime_error("career work time policy mismatch");
#endif
#ifdef PG_LAB_SANCTUARY_RESOURCE_FIX
    if(field(m,"sanctuary_resource_rules_version")!=sanctuary_resource_rules_version)
        throw std::runtime_error("sanctuary resource rules mismatch");
#endif
#if defined(PG_LAB_WORK_ACCIDENT_EXPERIMENT) || defined(PG_LAB_PREDATOR_RUNTIME_EXPERIMENT)
    if(field(m,"injury_severity_evidence_version")!=1)
        throw std::runtime_error("injury severity evidence mismatch");
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
    if(field(m,"recovery_runtime_version")!=injury::runtime::version)
        throw std::runtime_error("recovery runtime identity mismatch");
#endif
#endif
#ifdef PG_LAB_PREDATOR_RUNTIME_EXPERIMENT
    if(field(m,"predator_runtime_version")!=hazards::runtime::version)
        throw std::runtime_error("predator runtime policy mismatch");
#endif
#ifdef PG_LAB_WORK_ACCIDENT_EXPERIMENT
    if(field(m,"work_accident_version")!=work_accident::version)
        throw std::runtime_error("work accident policy mismatch");
#ifdef PG_LAB_COMBINED_HAZARD_EXPERIMENT
    if(field(m,"combined_hazard_version")!=1)
        throw std::runtime_error("combined hazard policy mismatch");
#ifdef PG_LAB_COMBINED_CONFLICT_EXPERIMENT
    if(field(m,"combined_conflict_version")!=1)throw std::runtime_error("combined conflict policy mismatch");
#else
    if(m.count("combined_conflict_version"))throw std::runtime_error("unexpected combined conflict policy");
#endif
#else
    if(m.count("combined_hazard_version"))
        throw std::runtime_error("unexpected combined hazard policy");
#endif
#endif
#ifdef PG_LAB_CONFLICT_RUNTIME_EXPERIMENT
    namespace c=local_conflict::runtime;
    if(field(m,"conflict_observation_version")!=local_conflict::observation::version||
       field(m,"conflict_runtime_version")!=c::version||field(m,"conflict_interval")!=c::interval||
       field(m,"conflict_gate_faces")!=c::rules.decisions.winning_faces||
       field(m,"conflict_escalation_faces")!=c::rules.escalation_faces||
       field(m,"conflict_max_damage")!=c::rules.maximum_damage)
        throw std::runtime_error("conflict runtime policy mismatch");
#endif
    if(field(m,"disease_roll_evidence_version")!=
#ifdef PG_LAB_WATER_TREATMENT_EXPERIMENT
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
       4||field(m,"pollution_exposure_version")!=pollution_exposure::version||
       field(m,"pollution_ledger_evidence_version")!=pollution::evidence_version||
       field(m,"disease_episode_version")!=disease_episode_version||
       field(m,"spectrum_impact_version")!=spectrum_impact::version||
       field(m,"spectrum_rate_policy_version")!=event_spectrum::rules_version||
       field(m,"disaster_personality_version")!=spectrum_disaster::personality_version||
#else
       3||
#endif
       field(m,"water_treatment_version")!=water_treatment::version
#else
       2
#endif
       )
        throw std::runtime_error("disease roll evidence schema mismatch");
    if(field(m,"rules_id")!=laws.id||field(m,"mechanic_bits")!=laws.mechanic_bits)
        throw std::runtime_error("run rules identity mismatch");
#ifdef PG_LAB_PERSONALITY_PARENTHOOD_EXPERIMENT
    if(field(m,"personality_law_version")!=personality_development::version||
       field(m,"parenthood_policy_version")!=personality_development::parenthood::version)
        throw std::runtime_error("personality run policy mismatch");
#endif
}
}
