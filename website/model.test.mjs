import test from "node:test";
import assert from "node:assert/strict";
import {fixture} from "./data.mjs";
import {validate,directory,hall,ageTicks,years,profileRoute,pageOf,lifeEvents} from "./model.mjs";

test("fixture validates and lists living/deceased",()=>{
 const m=validate(fixture);
 assert.equal(directory(m,true).length,6);
 assert.equal(directory(m,false).length,1);
 assert.equal(directory(m,true,"tibias")[0].citizen_id,"147");
 assert.equal(directory(m,true,"","discoveries")[0].citizen_id,"147");
});
test("permanent identity and final age",()=>{
 const m=validate(fixture),p=m.people.get("28");
 assert.equal(years(ageTicks(p),fixture),"85");
 assert.equal(profileRoute(fixture,p),profileRoute(fixture,{...p,alive:true}));
});
test("founders never dominate mortal rankings",()=>{
 const ranks=hall(validate(fixture));
 assert.deepEqual(ranks.map(r=>r.winners.map(p=>p.citizen_id)),[["28"],["91"],["147"]]);
});
test("invalid attribution and duplicate identity fail closed",()=>{
 const a=structuredClone(fixture);a.people[0].technology_finds=["5"];
 assert.throws(()=>validate(a),/attribution/);
 const b=structuredClone(fixture);b.people.push(b.people[0]);
 assert.throws(()=>validate(b),/Duplicate/);
});
test("unsupported live data and missing fields fail closed",()=>{
 const a=structuredClone(fixture);a.is_test=false;
 assert.throws(()=>validate(a),/test fixtures/);
 const b=structuredClone(fixture);delete b.people[0].attributes.strength;
 assert.throws(()=>validate(b),/attributes/);
});
test("unknown attributes and event history stay nullable",()=>{
 const a=structuredClone(fixture);a.people[0].attributes.strength=null;a.people[0].accomplishments=null;
 assert.equal(validate(a).people.get("1").attributes.strength,null);
});

test("large directories remain bounded and preserve every entry",()=>{
 const entries=Array.from({length:4096},(_,i)=>i);
 const all=[];
 for(let p=1;p<=pageOf(entries).pages;p++)all.push(...pageOf(entries,p).items);
 assert.deepEqual(all,entries);
 assert.equal(pageOf(entries,999).items.length,16);
 assert.equal(pageOf([]).page,1);
});
test("memorial timeline retains death and discoveries in chronological order",()=>{
 const m=validate(fixture);
 assert.deepEqual(lifeEvents(m,m.people.get("28")).map(e=>e.event_id),["1","2","8"]);
});
test("duplicate discoveries and invalid conditions are rejected",()=>{
 const a=structuredClone(fixture);a.events[5].technology_id=a.events[4].technology_id;
 assert.throws(()=>validate(a),/discovery identity/);
 const b=structuredClone(fixture);b.people[0].current_condition.health=101;
 assert.throws(()=>validate(b),/condition/);
});
test("incomplete discovery history cannot produce an all-time winner",()=>{
 const a=structuredClone(fixture);a.people[4].technology_finds=null;
 assert.equal(hall(validate(a))[2].winners.length,0);
});

test("captured trial data remains explicitly test-only",()=>{
 const a=structuredClone(fixture);a.sync_status="trial_snapshot";a.history_complete=false;
 assert.equal(validate(a).data.is_test,true);
 assert.equal(hall(validate(a))[2].winners.length,0);
 a.is_test=false;assert.throws(()=>validate(a),/test fixtures/);
});

import {buildLineage,familyRoute} from "./lineage.mjs";
test("family graph preserves deceased parents and unique generations",()=>{
 const m=validate(fixture),i=buildLineage(m);
 assert.deepEqual(i.children.get("28").map(p=>p.citizen_id),["147","152"]);
 assert.equal(i.depth.get("189"),3);
 assert.equal(i.depth.get("28"),1);
 assert.equal(new Set(i.people.map(p=>p.citizen_id)).size,i.people.length);
 assert.equal(familyRoute(fixture,m.people.get("28")),familyRoute(fixture,{...m.people.get("28"),alive:true}));
 const a=structuredClone(fixture);a.people.find(p=>p.citizen_id==="28").parents=["1"];
 assert.equal(buildLineage(validate(a)).depth.get("189"),null);
});
