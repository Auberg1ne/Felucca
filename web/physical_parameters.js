/* SPDX-License-Identifier: GPL-3.0-only */
/* Bounded transactions over the existing Link and existing editor sets/confirmed dump. */
(()=>{
 const err=(code,message=code)=>Object.assign(new Error(message),{code});
 const TRACK_IDS=Object.freeze([0,1,2,3,4,5,6,7,9,10,11,12,13,14,15,16,33,34,35,36,38,39,40,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,91,92,93,94,95,97,98,99,100,102,104,105,106,107,108,109,110,111,112,113,114,115,116,117]);
 const GLOBAL_IDS=Object.freeze([0,1,3,4,5,6,7,8,9,10,11,24]);
 const fingerprint=d=>JSON.stringify([d?.scope,d?.id,d?.fmt,d?.min,d?.max,d?.def,d?.label,d?.unit,d?.names]);
 const same=(a,b)=>a&&b&&a.track===b.track&&a.engine===b.engine&&a.type===b.type&&a.insert===b.insert;
 const equal=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 function supported(scope,id,d){return (scope===0?TRACK_IDS:scope===1?GLOBAL_IDS:[]).includes(id)&&d&&d.scope===scope&&d.id===id&&Number.isInteger(d.min)&&Number.isInteger(d.max)&&d.min<d.max;}
 function create(o){
  let authorized=false,suspended=false,closed=false,running=null,grant=null,scheduled=null,barrier=false,selection=null;
  const queue=new Map(),stats={coalesced:0,maxQueue:0,completed:0};
  const count=k=>{stats[k]=Math.min(0xffffffff,stats[k]+1);};
  const status=(j,s,detail='')=>{j.phase=s;j.detail=detail;if(o.states.get(j.key)===j&&o.alive())o.notify(j);};
  const cancel=()=>{for(const j of queue.values())status(j,'cancelled','Unsent edit cancelled');queue.clear();};
  const api={
   get authorized(){return authorized&&!suspended&&!closed;},get suspended(){return suspended;},get pending(){return queue.size+(running?1:0);},stats,
   enable(){if(closed||suspended||selection||!o.alive()||!o.valid())throw err('UNAVAILABLE','Resynchronize the current GRAIN context first');authorized=true;o.changed();},
   disable(){authorized=false;selection=null;barrier=false;cancel();grant=null;o.changed();},
   close(){closed=true;authorized=false;selection=null;barrier=false;cancel();grant=null;if(running)status(running,running.attempted?'uncertain':'stale','Session closed');},
   permit(r){return !closed&&o.alive()&&equal(r,grant)&&(barrier||(api.authorized&&running&&running.phase==='in-flight'));},
   transmitted(r){if(running&&equal(r,grant))running.attempted=true;},
   idle(){return scheduled||Promise.resolve();},
   async select(track){
    if(!api.authorized||!Number.isInteger(track)||track<0||track>=4)throw err('READ_ONLY');
    const token=selection={};authorized=false;cancel();o.changed();await api.idle();
    if(selection!==token||suspended)throw err('CANCELLED');
    if(closed||!o.alive())throw err('CLOSED');
    grant=[27,[track]];barrier=true;
    try{return await o.select(grant);}finally{grant=null;barrier=false;selection=null;}
   },
   enqueue(scope,id,value){
    const desc=o.descriptor(scope,id),key=scope+':'+id;
    if(!api.authorized)throw err('READ_ONLY');
    if(!supported(scope,id,desc)||!Number.isInteger(value)||value<desc.min||value>desc.max)throw err('UNSUPPORTED','Unsupported parameter or value');
    const context=o.context();if(!o.valid()||!context||!Number.isInteger(context.track)||context.track<0||context.track>3)throw err('CONTEXT');
    if(running?.key===key&&!queue.has(key)&&running.value===value&&same(running.context,context))return running;
    const prior=queue.get(key);
    if(prior&&same(prior.context,context)){prior.value=value;count('coalesced');status(prior,'queued','Latest value retained');return prior;}
    if(queue.size>=8)throw err('BUSY','Eight queued edits: final value not accepted; retry explicitly');
    const j={key,scope,id,value,context:{...context},desc:{...desc,names:desc.names?[...desc.names]:[]},phase:'queued',attempted:false,last:performance.now()};
    queue.set(key,j);o.states.set(key,j);stats.maxQueue=Math.max(stats.maxQueue,queue.size);status(j,'queued');
    if(!scheduled)scheduled=Promise.resolve().then(async()=>{
      try{while(queue.size&&api.authorized){
        const [k,j]=queue.entries().next().value;queue.delete(k);running=j;
        try{
          j.expected=o.confirmed(j);status(j,'checking');
          const actual=await o.io.run(j,{
            stage:s=>status(j,s),before:r=>{if(!api.authorized||!o.alive())throw err('CANCELLED');grant=r;status(j,'in-flight');},
          });
          if(!o.alive()||closed)throw err('CLOSED');
          o.commit(j,actual);count('completed');status(j,'confirmed',actual===j.value?'Device readback confirmed':'Device normalized or externally changed value: '+actual);
        }catch(e){
          const phase=j.attempted&&e.code!=='REJECTED'?'uncertain':!j.attempted&&['CANCELLED','CLOSED'].includes(e.code)?'cancelled':'rejected';
          status(j,phase,e.message);authorized=false;suspended=phase!=='cancelled';cancel();o.changed();
        }finally{grant=null;running=null;}
      }}finally{scheduled=null;o.changed();}
    });
    return j;
   },
  };return api;
 }
 function wireIO(E,info,request){
  const scalar=(r,s,t,id)=>E.stableScalarReply(r,s,t,id).value;
  const context=async(s,track)=>{
   const tr=E.parse[E.CMD.TRACK](await request(E.req.track()));
   if(tr.ntrk!==info.ntrk||tr.sel!==track||!tr.tracks[track])throw err('CONTEXT','Hardware track changed; resynchronize');
   const type=scalar(await request(E.stableScalarRequest(s,track,103)),s,track,103);
   const insert=scalar(await request(E.stableScalarRequest(s,track,96)),s,track,96);
   return {track,engine:tr.tracks[track].engine,type,insert};
  };
  return {run:(j,h)=>E.stableTransaction(info,request,async s=>{
   const before=await context(s,j.context.track);if(!same(before,j.context))throw err('CONTEXT','Engine/personality/INSERT changed; resynchronize');
   const d=E.parse[E.CMD.DESC](await request(E.req.desc(j.scope,j.id)));
   if(fingerprint(d)!==fingerprint(j.desc))throw err('CONTEXT','Descriptor changed; resynchronize');
   const read=async()=>{
    if(!j.scope)return scalar(await request(E.stableScalarRequest(s,j.context.track,j.id)),s,j.context.track,j.id);
    const r=await request(E.req.get(1,j.id));if(r.length!==4||r[0]!==1||r[1]!==j.id)throw err('MALFORMED','Invalid GET echo');
    return E.parse[E.CMD.GET](r).value;
   };
   if(await read()!==j.expected)throw err('CONFLICT','Hardware value changed; refresh without overwriting it');
   const wire=j.scope?E.req.set(1,j.id,j.value):E.stableScalarRequest(s,j.context.track,j.id,j.value);
   h.before(wire);const ack=await request(wire);
   if(!j.scope){
    if(ack.length===6&&ack[0]===2&&ack[2]===1&&ack[3]===1&&ack[4]===s.nonce%128&&ack[5]===(s.nonce>>7)&&ack[1]>=1&&ack[1]<=5)throw err('REJECTED','Device rejected parameter (rc '+ack[1]+')');
    scalar(ack,s,j.context.track,j.id);
   }else if(ack.length!==4||ack[0]!==1||ack[1]!==j.id)throw err('MALFORMED','Invalid SET acknowledgement');
   h.stage('verifying');const actual=await read();
   if(!Number.isInteger(actual)||actual<j.desc.min||actual>j.desc.max)throw err('MALFORMED','Readback outside validated descriptor range');
   if(!same(await context(s,j.context.track),before))throw err('CONTEXT','Context changed after write; result uncertain');
   return actual;
  })};
 }
 globalThis.CGParameters=Object.freeze({TRACK_IDS,GLOBAL_IDS,supported,fingerprint,same,create,wireIO});
})();
