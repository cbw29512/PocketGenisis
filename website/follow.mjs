// Optional local follower; never sends commands or advances world time.
export function createFollower({apply,status,fetcher=fetch,interval=5000}){
 let generation=0,timer=null,active=false,world=null,tick=null;
 function stop(){active=false;++generation;clearTimeout(timer);timer=null;world=null;tick=null}
 async function poll(token){
  try{
   const response=await fetcher("./api/trial.json",{cache:"no-store",signal:AbortSignal.timeout(8000)});
   if(!response.ok)throw new Error("Gateway unavailable");
   const report=await response.json();
   if(token!==generation)return;
   const data=report.snapshot;
   if(!["observed","stale","waiting"].includes(report.status))throw new Error("Invalid gateway status");
   if(data){
    if(data.is_test!==true||data.sync_status!=="trial_snapshot")throw new Error("Not a test snapshot");
    if(world!==null&&(data.world_id!==world||BigInt(data.tick)<tick))throw new Error("World identity or tick changed unexpectedly");
    if(world===null||BigInt(data.tick)>tick){
     apply(data);world=data.world_id;tick=BigInt(data.tick);
    }
   }
   status((report.status==="observed"?"Recent test observation":report.status==="stale"?"Stale / offline test observation":"Waiting for test data")+" · "+report.reason);
  }catch(error){
   if(token!==generation)return;
   console.warn("Test follower unavailable",error);
   status("Gateway unavailable · last view retained");
  }finally{
   if(active&&token===generation)timer=setTimeout(()=>poll(token),interval);
  }
 }
 function start(){stop();active=true;poll(generation)}
 return {start,stop};
}
