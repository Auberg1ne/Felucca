// SPDX-License-Identifier: GPL-3.0-only
import fs from 'node:fs';import vm from 'node:vm';import assert from 'node:assert/strict';
const ctx=vm.createContext({performance,setTimeout,clearTimeout,console});vm.runInContext(fs.readFileSync(new URL('physical_parameters.js',import.meta.url),'utf8'),ctx);const P=ctx.CGParameters;
let checks=0;const ok=v=>{assert(v);checks++;},throws=(fn,re)=>{assert.throws(fn,re);checks++;};
function fixture(){
 let value=0,live=true,context={track:0,engine:8,type:0,insert:0},hook=null;
 const states=new Map(),history=[],desc={scope:0,id:106,fmt:0,min:-50,max:50,def:0,label:'CUT',unit:'',names:[]};let api;
 api=P.create({states,alive:()=>live,valid:()=>live,descriptor:(scope,id)=>({...desc,scope,id}),context:()=>context,confirmed:()=>value,
  io:{async run(j,h){if(hook)return hook(j,h);h.before([82,[j.value]]);ok(api.permit([82,[j.value]]));api.transmitted([82,[j.value]]);value=j.value;history.push(value);h.stage('verifying');await Promise.resolve();return value;}},
  commit(j,v){value=v;},notify(){},changed(){},select:async r=>{history.push(r);return r;}});
 return {api,states,history,desc,get value(){return value;},set hook(h){hook=h;},set live(v){live=v;},set context(v){context=v;}};
}
let f=fixture();throws(()=>f.api.enqueue(0,106,1),/READ_ONLY/);ok(!f.api.permit([82,[1]]));f.api.enable();ok(f.history.length===0);for(let n=0;n<10000;n++)f.api.enqueue(0,106,n%51);ok(f.api.pending===1);await f.api.idle();ok(f.value===9999%51&&f.history.length===1&&f.api.stats.coalesced===9999);ok(f.states.get('0:106').phase==='confirmed');
for(const id of [8,17,37,96,103,118,119,255])throws(()=>f.api.enqueue(0,id,1),/Unsupported/);
for(const value of [-51,51,NaN,1.5])throws(()=>f.api.enqueue(0,106,value),/Unsupported/);
f=fixture();f.api.enable();for(let i=0;i<8;i++)f.api.enqueue(0,[0,1,2,3,4,5,6,7][i],1);throws(()=>f.api.enqueue(0,9,1),/Eight queued/);ok(f.api.stats.maxQueue===8);f.api.disable();await f.api.idle();ok(f.history.length===0&&f.api.pending===0);
// Already transmitted operations reconcile after disabling; no false cancellation.
f=fixture();let release;f.hook=async(j,h)=>{h.before([82,[1]]);f.api.transmitted([82,[1]]);await new Promise(r=>release=r);h.stage('verifying');return 2;};f.api.enable();f.api.enqueue(0,106,1);await Promise.resolve();f.api.disable();release();await f.api.idle();ok(f.value===2&&f.states.get('0:106').phase==='confirmed'&&!f.api.authorized);
// Applied/lost ACK and dropped-before-device are both uncertain once send was attempted.
for(const applied of [true,false]){f=fixture();f.hook=async(j,h)=>{h.before([82,[1]]);f.api.transmitted([82,[1]]);if(applied)f.history.push(1);throw Error('timeout');};f.api.enable();f.api.enqueue(0,106,1);f.api.enqueue(0,107,2);await f.api.idle();ok(f.states.get('0:106').phase==='uncertain'&&f.api.suspended&&!f.api.authorized);ok(f.states.get('0:107').phase==='cancelled');throws(()=>f.api.enable(),/Resynchronize/);ok(f.history.length===+applied);}
// Native refusal is explicit; never mislabelled confirmed.
f=fixture();f.hook=async(j,h)=>{h.before([82,[1]]);f.api.transmitted([82,[1]]);throw Object.assign(Error('refused'),{code:'REJECTED'});};f.api.enable();f.api.enqueue(0,106,1);await f.api.idle();ok(f.states.get('0:106').phase==='rejected'&&f.value===0);
f=fixture();f.hook=async()=>{throw Object.assign(Error('external change'),{code:'CONTEXT'});};f.api.enable();f.api.enqueue(0,106,1);await f.api.idle();ok(f.states.get('0:106').phase==='rejected'&&f.history.length===0);
// Context barrier cancels unsent work, drains sent work, then permits exactly TRACK.
f=fixture();f.api.enable();f.api.enqueue(0,106,1);await f.api.select(2);ok(f.history.length===1&&f.history[0][0]===27&&!f.api.authorized);ok(f.value===0);
f=fixture();f.api.enable();const selecting=f.api.select(2);f.api.disable();await assert.rejects(selecting,/CANCELLED/);checks++;ok(f.history.length===0);
f=fixture();f.api.enable();f.api.enqueue(0,106,1);f.api.close();f.live=false;await f.api.idle();ok(f.value===0&&!f.api.permit([82,[1]]));
// A context failure while a selection barrier drains must cancel that barrier.
f=fixture();let fail;f.hook=async()=>{await new Promise(r=>fail=r);throw Object.assign(Error('context changed'),{code:'CONTEXT'});};
f.api.enable();f.api.enqueue(0,106,1);await Promise.resolve();const blockedSelection=f.api.select(1);fail();await assert.rejects(blockedSelection,/CANCELLED/);checks++;ok(f.states.get('0:106').phase==='rejected'&&f.history.length===0);
// Request approval cannot authorize a different raw frame or a storage/updater command.
vm.runInContext(fs.readFileSync(new URL('physical_connection.js',import.meta.url),'utf8'),ctx);
let rawCalls=0;
class AlteredLink {
 constructor(send){this.send=send;}
 request(){try{this.send([240,125,70,76,11,0,0,1,0,247]);return Promise.resolve([]);}catch(e){return Promise.reject(e);}}
 close(){} hasQueued(){return false;}
}
const guarded=ctx.CGPhysical.readOnlyLink(AlteredLink,()=>rawCalls++,()=>true,()=>true);
await assert.rejects(guarded.request([3,[1,0,0,64]]),/READ_ONLY/);checks++;ok(rawCalls===0);
for(const r of [[11,[0,0,1,0]],[82,[2,1,1,1,0,0,118,0,0,64]],[3,[0,106,0,64]],[3,[1,20,0,64]]]){await assert.rejects(guarded.request(r),/writes/);checks++;}
console.log(JSON.stringify({status:'PASS',checks,bounds:{pendingKeys:8,inFlight:1},rapidInputs:10000,scope:'deterministic controller tests; simulated IO, not physical'}));
