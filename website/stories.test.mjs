import test from "node:test";
import assert from "node:assert/strict";
import {ageLabel,storySelections} from "./stories.mjs";
import {sourceMode,deviceMetrics} from "./world_source.mjs";
import {directory} from "./model.mjs";
const people=[{citizen_id:"1",founder_flag:true,alive:true,birth_tick:"0"},{citizen_id:"3",alive:true,birth_tick:"1"},{citizen_id:"4",alive:true,birth_tick:"40000"},{citizen_id:"5",alive:false,birth_tick:"2",death_tick:"50000"},{citizen_id:"6",alive:false,birth_tick:"3",death_tick:"55000"}];
const model={people:new Map(people.map(p=>[p.citizen_id,p]))};
test("Story selections use recorded dates and exclude founders",()=>{
 const s=storySelections(model);
 assert.deepEqual(s.newest.map(p=>p.citizen_id),["4","3"]);
 assert.equal(s.oldest.citizen_id,"3");assert.equal(s.remembered[0].citizen_id,"6");
 assert.equal(directory(model,false,"","recent")[0].citizen_id,"6");
 assert.equal(ageLabel(0,{ticks_per_year:"43200"}),"Less than a month");
 assert.equal(ageLabel(3600,{ticks_per_year:"43200"}),"1 month");
});
test("Physical world statistics never substitute research totals",()=>{
 assert.equal(sourceMode("?world=elecrow"),"elecrow");assert.equal(sourceMode(""),"research");
 const data={sync_status:"trial_snapshot",tick:"86400",ticks_per_year:"43200",people};
 const metrics=Object.fromEntries(deviceMetrics(data));
 assert.equal(metrics["Recorded living"],3);assert.equal(metrics["Recorded deceased"],2);
 assert.throws(()=>deviceMetrics({...data,sync_status:"research_snapshot"}));
});
