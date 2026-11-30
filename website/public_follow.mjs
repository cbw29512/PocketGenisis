// A public visitor sees only the latest published report, never a synthetic world.
export function followAnnual({apply,status,fetcher=fetch,interval=900000}){
 let last=null,timer=null,active=false,busy=false;
 async function refresh(){
  if(busy||document.hidden)return;
  busy=true;
  try{
   const response=await fetcher("/api/annual",{signal:AbortSignal.timeout(8000)});
   if(!response.ok)throw Error("Annual report unavailable");
   const data=await response.json();
   if(data.status==="waiting"){status("Awaiting first annual test report");return}
   const snapshot=data.snapshot;
   if(data.status!=="published"||snapshot?.sync_status!=="trial_snapshot"||
    BigInt(data.year)!==BigInt(snapshot.tick)/BigInt(snapshot.ticks_per_year)||
    !Number.isFinite(Date.parse(data.published_at)))throw Error("Invalid report");
   if(last&&(last.snapshot.world_id!==snapshot.world_id||BigInt(data.year)<BigInt(last.year)))
    throw Error("Report identity or year regressed");
   if(!last||BigInt(data.year)>BigInt(last.year)){apply(snapshot);last=data}
   const age=Math.max(0,Date.now()-Date.parse(last.published_at));
   status("Test world · Report year "+last.year+" · Published "+new Date(last.published_at).toLocaleString()+
    (age>1800000?" · No recent report":"")+" · Next report follows the simulation clock");
  }catch(error){console.warn("Annual refresh failed",error);status("Report service unavailable · last report retained")}
  finally{busy=false}
 }
 function visible(){if(!document.hidden)refresh()}
 function start(){if(active)return;active=true;refresh();timer=setInterval(refresh,interval);document.addEventListener("visibilitychange",visible)}
 function stop(){active=false;clearInterval(timer);document.removeEventListener("visibilitychange",visible)}
 return {start,stop};
}
