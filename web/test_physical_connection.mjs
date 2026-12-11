// SPDX-License-Identifier: GPL-3.0-only
import fs from 'node:fs';import vm from 'node:vm';import assert from 'node:assert/strict';
const html=fs.readFileSync(new URL('editor.html',import.meta.url),'utf8');
const proto=html.slice(html.indexOf('/*PROTO-BEGIN*/'),html.indexOf('/*PROTO-END*/'));
const ctx=vm.createContext({setTimeout,clearTimeout,setInterval,clearInterval,console,AbortController});
vm.runInContext(fs.readFileSync(new URL('physical_connection.js',import.meta.url),'utf8'),ctx);
const P=ctx.CGPhysical,E=vm.runInContext(proto+';({Link,frame,parse,req})',ctx);let checks=0;
const ok=(v)=>{assert(v);checks++;};const reject=async(p,re)=>{await assert.rejects(p,re);checks++;};
for(const c of [3,7,8,11,12,13,14,18,19,20,21,22,28,32,35,38,64,67,69,71])for(let n=0;n<13;n++)ok(!P.allowed([c,Array(n).fill(0)]));
for(const r of [[27,[0]],[31,[0,1,0,64]],[9,[1,0]],[82,[2,1,1,1,0,0,1,0,0,64]],[82,[4,1,1,1,0]],[1,[0]],[5,[2,1]],[82,[3,1,1,0,0,0]]])ok(!P.allowed(r));
for(const r of [[1,[]],[15,[]],[27,[]],[5,[0,117]],[9,[2,3]],[82,[0,1,1,1,0,119,0]],[82,[3,1,1,1,0,3]],[82,[5,1,1,1,0]]])ok(P.allowed(r));
let sent=0,live=true,L;L=P.readOnlyLink(E.Link,b=>{sent++;queueMicrotask(()=>L.receive(E.frame(b[4],[1])));},()=>live);
ok((await L.request([1,[]]))[0]===1);await reject(L.request([3,[0,0,0,64]]),/writes/);ok(sent===1);live=false;await reject(L.request([1,[]]),/CLOSED/);L.close();
const silent=P.readOnlyLink(E.Link,()=>{},()=>true);const pending=Array.from({length:4},()=>silent.request([1,[]]).catch(e=>e));await reject(silent.request([1,[]]),/BUSY/);silent.close();ok((await Promise.all(pending)).every(x=>x.message==='closed'));
let timed=P.readOnlyLink(E.Link,()=>{},()=>true);await reject(timed.request([1,[]]),/timeout/);timed.close();
let bad=P.readOnlyLink(E.Link,()=>{},()=>true),wait=bad.request([1,[]]);bad.receive([240,125,70,76,1,...Array(700).fill(0),247]);await reject(wait,/closed/);
await reject(P.attach({}, {}, {}, E.Link,()=>true,()=>{},new AbortController().signal),/Invalid MIDI ports/);
const info={version:'FELUCCA 1.5',nengines:1,engines:['GRAIN'],pcount:118,pe0:110,gcount:32,nstep:16,ntrk:4,stable:{count:119}};
ok(P.validateInfo(info)===info);ok(P.validateInfo({...info,unknownCapability:123}).unknownCapability===123);ok(!('unknownCapability' in P.capabilities(info)));ok(P.capabilities(info).grainstorm.startsWith('unknown'));ok(P.capabilities(info).userSlots===null);ok(P.capabilities({...info,engines:['GRAIN','SAMPLE'],nengines:2,engineOnly:1}).grain==='unsupported');ok(P.capabilities(info,{nslots:8}).userSlots===8);
for(const change of [{stable:null},{stable:{unsupported:true}},{version:'OTHER'},{pcount:255},{engines:[]},{ntrk:9},{nstep:128}]){assert.throws(()=>P.validateInfo({...info,...change}),/Unsupported|requires/);checks++;}
// Cancellation during open retains a per-port lease until the old operation settles.
let complete;const input={id:'test-input',onmidimessage:null,open:()=>new Promise(r=>complete=r),close:async()=>{}},output={id:'test-output',send(){},open:async()=>{},close:async()=>{}};
const a=new AbortController(),d={};let active=true;const opening=P.attach(d,input,output,E.Link,()=>active,()=>{},a.signal);await Promise.resolve();active=false;a.abort();await reject(opening,/CANCELLED/);
await reject(P.attach({},{...input},output,E.Link,()=>true,()=>{},new AbortController().signal),/Previous port/);complete();await d.cleanup();ok(input.onmidimessage===null);
input.open=async()=>{};const next={};await P.attach(next,input,output,E.Link,()=>true,()=>{},new AbortController().signal);ok(typeof input.onmidimessage==='function');await next.cleanup();ok(input.onmidimessage===null);
// Old receive callback cannot enter the replacement session.
let oldActive=true,oldSeen=0;const old=P.readOnlyLink(E.Link,()=>{oldSeen++;},()=>oldActive);const oldRequest=old.request([1,[]]).catch(e=>e);oldActive=false;old.close();old.receive(E.frame(1,[1]));ok((await oldRequest).message==='closed'&&oldSeen===1);
console.log(JSON.stringify({status:'PASS',checks,scope:'simulated transport/policy/port lifecycle; no physical FM1',bounds:{queued:4,replyBytes:664,requestMs:800,openMs:2000}}));
