import test from "node:test";
import assert from "node:assert/strict";
import {mortalitySummary} from "./mortality_view.mjs";
const year=43200n;
const person=(id,age,cause,alive=false,founder_flag=false)=>({citizen_id:String(id),birth_tick:"0",observed_tick:String(BigInt(age)*year),death_cause:cause,alive,founder_flag});
test("Counts each recorded mortal death once, preserves legacy causes and excludes living people",()=>{
 const records=[person(1,200,"",true,true),person(3,47,"Old age"),person(4,85,"Old age"),person(5,4,"Disease"),person(6,0,"Fatal birth"),person(7,26,"",true)];
 const s=mortalitySummary({data:{ticks_per_year:"43200"},people:new Map(records.map(p=>[p.citizen_id,p]))});
 assert.equal(s.total,4);assert.equal(s.earlyOldAge,1);
 assert.deepEqual(Object.fromEntries(s.causes),{"Old age":2,"Disease":1,"Fatal birth":1});
 assert.equal(s.ages.reduce((n,a)=>n+a.count,0),4);
 assert.equal(s.meanCompletedAge,34);
});
test("Empty mortality ledger has no mean",()=>{
 const s=mortalitySummary({data:{ticks_per_year:"43200"},people:new Map()});
 assert.equal(s.total,0);assert.equal(s.meanCompletedAge,null);
});
