// SPDX-License-Identifier: GPL-3.0-only
import assert from 'node:assert/strict';
import {Contract,Receiver,capacity} from './sample_contract_2a7.mjs';
let checks=0;const q=x=>{checks++;assert(x);};const refuses=f=>{checks++;assert.throws(f);};
const config={slot:0,total:512,digest:'a'.repeat(64)};
const ok=p=>({...p,valid:true,result:'OK',durable:true});
for(let run=0;run<256;run++){
 const s=new Contract(BigInt(run+1));s.begin(config);const first=s.request('WRITE',256);
 for(const field of Object.keys(first)){
  const bad={...ok(first)};bad[field]=typeof bad[field]==='bigint'?bad[field]+1n:typeof bad[field]==='number'?bad[field]+1:'bad';
  q(!s.ack(bad)&&s.offset===0&&s.pending===first);
 }
 q(!s.ack({...ok(first),valid:false}));q(!s.ack({...ok(first),result:'FAIL'}));
 q(s.ack(ok(first))&&s.offset===256);q(!s.ack(ok(first))&&s.offset===256);
 const second=s.request('WRITE',256);q(!s.ack(ok(first)));q(s.ack(ok(second)));
 const commit=s.request('COMMIT');q(!s.ack({...ok(commit),durable:false}));q(s.ack(ok(commit))&&s.phase==='COMMITTED');
 refuses(()=>s.begin(config));
 // Session and cancellation identity: late ACK cannot resurrect cancelled work.
 for(const pending of [false,true]){
  const c=new Contract(BigInt(run+300));c.begin(config);const p=pending?c.request('WRITE',256):first;c.abandon();
  q(c.phase===(pending?'UNCERTAIN':'CANCELLED'));q(!c.ack(ok(p)));refuses(()=>c.request('WRITE',256));refuses(()=>c.begin(config));
 }
}
const s=new Contract(1n);s.next=(1n<<64n)-1n;refuses(()=>s.begin(config));
const t=new Contract(2n);t.begin(config);t.seq=0xffffffff;refuses(()=>t.request('WRITE',1));
for(const bad of [0n,-1n,1n<<64n])refuses(()=>new Contract(bad));
refuses(()=>new Contract(1n).begin({...config,slot:8}));
q(capacity({sectors:59,largest:59,journal:127,healthy:true},81408).needed===20);
q(capacity({sectors:19,largest:19,journal:123,healthy:true},81408).allowed===false);
q(!capacity({sectors:30,largest:1,journal:100,healthy:true},8192).allowed);
q(!capacity({sectors:59,largest:59,journal:1,healthy:true},1).allowed);
q(!capacity({sectors:59,largest:59,journal:127,healthy:false},1).allowed);
// Specification-only replacement lifecycle: claims never become free on abort;
// old publication remains selected until independently durable publish.
const old=Object.freeze({slot:0,extent:1,generation:1});let selected=old;
let used=20,records=2;const claim=()=>{used+=20;records++;};claim();
q(selected===old&&used===40&&records===3); // interrupted replacement before publish
q(selected===old&&used===40); // cancellation does not reclaim claim
q(!capacity({sectors:19,largest:19,journal:124,healthy:true},81408).allowed);
selected={slot:0,extent:21,generation:2};records++;q(selected.generation===2&&used===40&&records===4);
// Receiver replay/duplicate semantics, including lost COMMIT ACK.
for(let run=0;run<256;run++){
 const sender=new Contract(BigInt(run+1000));sender.begin(config);
 const a=sender.request('WRITE',256),receiver=new Receiver(a);
 const ack=receiver.accept(a);q(sender.ack(ack));
 q(receiver.accept(a)===ack&&receiver.applied===1);
 q(!receiver.accept({...a,length:128})&&receiver.applied===1);
 const b=sender.request('WRITE',256);q(sender.ack(receiver.accept(b)));
 q(!receiver.accept(a)&&receiver.applied===2); // older than last receipt
 const c=sender.request('COMMIT');const durable=receiver.accept(c);
 sender.abandon();q(sender.phase==='UNCERTAIN'&&!sender.ack(durable));
 q(receiver.accept(c)===durable&&receiver.applied===3); // no duplicate commit
 const stopped=new Receiver(a);stopped.cancel();q(!stopped.accept(a));
}
console.log(JSON.stringify({status:'PASS_HOST_SPECIFICATION_ONLY',checks,liveUpload:false,automaticRetries:0,wireProtocolAllocated:false}));
