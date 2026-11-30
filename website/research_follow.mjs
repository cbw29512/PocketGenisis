import {validateResearch} from "./research_model.mjs";
export async function decodeResearch(report){
 if(report.status!=="published"||report.encoding!=="gzip-base64"||typeof report.payload!=="string"||report.payload.length>2000000||!Number.isFinite(Date.parse(report.published_at)))throw Error("Invalid publication");
 const bytes=Uint8Array.from(atob(report.payload),c=>c.charCodeAt(0));
 const stream=new Blob([bytes]).stream().pipeThrough(new DecompressionStream("gzip"));
 const raw=await new Response(stream).text();
 if(raw.length>24000000)throw Error("Snapshot too large");
 const data=JSON.parse(raw);
 validateResearch(data);
 if(data.tick!==report.tick||data.world_id!==report.world_id||data.research.run_id!==report.run_id||data.research.seed!==report.seed)throw Error("Publication mismatch");
 return data;
}
export function followResearch({apply,status,interval=120000,fetcher=fetch}){
 let busy=false,last=null,timer;
 async function refresh(){
  if(busy||document.hidden)return;
  busy=true;
  try{
   const res=await fetcher("/api/research",{signal:AbortSignal.timeout(20000)});
   if(!res.ok)throw Error("Research report unavailable");
   const report=await res.json();
   if(report.status==="waiting"){status(last?"Research report pending · last records retained":"Awaiting first detailed NucBox research report");return}
   if(!last||last.world_id!==report.world_id||BigInt(report.tick)>BigInt(last.tick)){
    const data=await decodeResearch(report);apply(data);last=report;
   }else if(BigInt(report.tick)<BigInt(last.tick))throw Error("Regressed observation");
   const stale=Date.now()-Date.parse(last.published_at)>360000&&last.status==="published";
   status("NucBox detailed records · Seed "+last.seed+" · Year "+(Number(last.tick)/43200).toFixed(2)+" · Published "+new Date(last.published_at).toLocaleString()+(stale?" · No recent update":""));
  }catch(error){console.warn("Detailed research refresh failed",error);status(last?"Detailed feed unavailable · last records retained":"Detailed research records unavailable")}
  finally{busy=false}
 }
 return {start(){refresh();timer=setInterval(refresh,interval);document.addEventListener("visibilitychange",refresh)},stop(){clearInterval(timer);document.removeEventListener("visibilitychange",refresh)}};
}
