import test from "node:test";
import assert from "node:assert/strict";
import {fixture} from "./data.mjs";
import {validate,directory,hall,ageTicks,years,profileRoute} from "./model.mjs";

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
