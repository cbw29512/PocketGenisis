import test from "node:test";
import assert from "node:assert/strict";
import {validateTicker,tickerMetrics} from "./ticker_model.mjs";
const snapshot={schema:1,source:"nucbox_research",run_id:"a".repeat(32),revision:"b".repeat(40),profile:"annual-senescence-expanded",status:"sample",seed:43,tick:43200,target_ticks:43200000,ticks_per_year:43200,living:8,births:7,deaths:1,infants:1,children:1,adolescents:1,adults:2,elders:1,founders:2,pregnancies:1};
test("Population ticker preserves totals and labels",()=>{
 const s=validateTicker({...snapshot,private_path:"not public"});
 assert.equal(s.private_path,undefined);
 assert.deepEqual(tickerMetrics(s)[0],["Simulated years","1.00"]);
 assert.deepEqual(tickerMetrics(s)[1],["Population",8]);
});
test("Reject inconsistent or invalid observation",()=>{
 for(const change of [{living:9},{infants:2},{births:-1},{tick:43200001},{status:"complete"},{founders:0},{seed:"43"},{run_id:"unknown"}])assert.throws(()=>validateTicker({...snapshot,...change}));
});
