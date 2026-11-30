import test from "node:test";
import assert from "node:assert/strict";
import {authorized,readJson,apiHeaders} from "../netlify/lib/public_security.mjs";

const key="a".repeat(64);
const request=(body,headers={})=>new Request("https://example.invalid/api/test",{method:"POST",body,headers:{"content-type":"application/json","content-length":String(Buffer.byteLength(body)),...headers}});
test("Reject missing, malformed and incorrect publisher credentials",()=>{
 for(const value of ["","Bearer "+key+"x","Bearer "+"b".repeat(64),"Basic "+key]){
  assert.equal(authorized(request("{}",{authorization:value}),key),false);
 }
 assert.equal(authorized(request("{}",{authorization:"Bearer "+key}),key),true);
 assert.equal(authorized(request("{}",{authorization:"Bearer short"}),"short"),false);
});
test("Bound body reads even with dishonest content-length",async()=>{
 assert.deepEqual(await readJson(request('{"ok":true}'),100),{ok:true});
 await assert.rejects(readJson(request("{}",{"content-type":"text/plain"}),100));
 await assert.rejects(readJson(request("{}",{"content-length":"1"}),100));
 await assert.rejects(readJson(request("{}",{"content-length":"1000"}),100));
 await assert.rejects(readJson(request("{}",{"content-length":"3"}),100));
 await assert.rejects(readJson(request("not json"),100));
 assert.equal(apiHeaders["X-Frame-Options"],"DENY");
});
