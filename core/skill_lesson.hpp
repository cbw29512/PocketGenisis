#pragma once
#include "world.hpp"
#include <cstdlib>
namespace genesis::skills {
// This primitive must be called only after exclusive lesson reservation.
// No automatic scheduler yet: an idle reservation can belong to other work.
inline bool available_for_lesson(const Citizen& c,std::uint64_t tick) noexcept {
    return c.id&&c.health>=50&&c.hunger<12&&c.thirst<12&&c.action==Action::idle&&
           life_stage(c,tick)>=LifeStage::adolescent;
}
inline unsigned learning_rate(const Citizen& c,std::uint64_t tick) noexcept {
    return 80u+(effective_score(c,c.intelligence,tick,Capability::intelligence)*40u+50u)/100u;
}
inline bool lesson(Citizen& mentor,Citizen& learner,Id id,std::uint64_t tick) noexcept {
    if(mentor.id==learner.id||!enabled(id)||!available_for_lesson(mentor,tick)||
       !available_for_lesson(learner,tick)||life_stage(mentor,tick)<LifeStage::adult||
       std::abs(int(mentor.x)-int(learner.x))+std::abs(int(mentor.y)-int(learner.y))>1||
       level(experience(mentor.skills,id))<4||level(experience(learner.skills,id))>=3)return false;
    if(!award(learner.skills,id,learning_rate(learner,tick),25000))return false;
    mentor.action=Action::teach_skill;learner.action=Action::learn_skill;
    return true;
}
}
