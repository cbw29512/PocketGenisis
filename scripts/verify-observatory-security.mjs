// Run after a production deployment. No credentials or world mutations.
import assert from "node:assert/strict";
const base="https://pocketgenesis.netlify.app";
const fetchSafe=(path,options={})=>fetch(base+path,{...options,redirect:"error",signal:AbortSignal.timeout(15000)});
try{
 const page=await fetchSafe("/");
 assert.equal(page.status,200);
 const csp=page.headers.get("content-security-policy")??"";
 for(const rule of ["default-src 'none'","script-src 'self'","frame-ancestors 'none'","form-action 'none'"])assert.ok(csp.includes(rule),"Missing CSP: "+rule);
 assert.equal(page.headers.get("x-frame-options"),"DENY");
 assert.equal(page.headers.get("x-content-type-options"),"nosniff");
 assert.ok(page.headers.get("strict-transport-security"),"Missing HSTS");
 await page.body?.cancel();
 for(const endpoint of ["ticker","research","annual"]){
  // Empty JSON, intentionally NO credential. Never send a real mutation.
  const denied=await fetchSafe("/api/"+endpoint,{method:"POST",headers:{"Content-Type":"application/json"},body:"{}"});
  assert.equal(denied.status,401,endpoint+" did not reject unauthenticated POST");
  await denied.body?.cancel();
  const res=await fetchSafe("/api/"+endpoint);
  assert.equal(res.status,200,endpoint+" read unavailable");
  assert.equal(res.headers.get("x-content-type-options"),"nosniff");
  assert.equal(res.headers.get("x-frame-options"),"DENY");
  const body=await res.json();
  assert.ok(["published","waiting"].includes(body.status),endpoint+" unexpected status");
  console.log(endpoint+": anonymous write rejected; public read "+body.status);
 }
 console.log("Production security smoke checks passed.");
}catch(error){console.error("Deployment verification failed:",error.message);process.exitCode=1}
