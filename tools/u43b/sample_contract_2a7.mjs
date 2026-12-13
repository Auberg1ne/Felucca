// SPDX-License-Identifier: GPL-3.0-only
// HOST-ONLY specification model. No editor import, wire command or upload grant.
// Tokens are externally established per device/client epoch; no random source or
// persistent token allocation is implemented. No wrap reuse is permitted.
const U64=(1n<<64n)-1n;
export class Contract {
 constructor(epoch){if(typeof epoch!=='bigint'||epoch<=0n||epoch>U64)throw Error('epoch');this.epoch=epoch;this.next=0n;this.phase='IDLE';this.pending=null;this.last=null;}
 begin({slot,total,digest}){
  if(this.phase!=='IDLE'||this.next===U64||!Number.isInteger(slot)||slot<0||slot>=8||!Number.isInteger(total)||total<=0||total>81408||!(/^[a-f0-9]{64}$/).test(digest))throw Error('refused');
  this.id=++this.next;this.slot=slot;this.total=total;this.digest=digest;this.offset=0;this.seq=0;this.phase='ACTIVE';this.last=null;
 }
 request(op,length=0){
  if(this.phase!=='ACTIVE'||this.pending||!['WRITE','COMMIT'].includes(op)||this.seq===0xffffffff)throw Error('refused');
  if(op==='WRITE'&&(!Number.isInteger(length)||length<=0||length>256||this.offset+length>this.total))throw Error('length');
  if(op==='COMMIT'&&(this.offset!==this.total||length!==0))throw Error('incomplete');
  this.pending=Object.freeze({epoch:this.epoch,id:this.id,slot:this.slot,digest:this.digest,total:this.total,seq:++this.seq,op,offset:this.offset,length});
  return this.pending;
 }
 ack(a){
  if(this.phase!=='ACTIVE'||!this.pending)return false;
  const p=this.pending;
  if(!a||Object.keys(p).some(k=>a[k]!==p[k])||a.valid!==true||a.result!=='OK')return false;
  // COMMIT ACK is meaningful only with independently verified durable evidence.
  if(p.op==='COMMIT'&&a.durable!==true)return false;
  this.pending=null;this.last=p;
  if(p.op==='COMMIT')this.phase='COMMITTED';else this.offset+=p.length;
  return true;
 }
 abandon(){if(this.phase==='ACTIVE')this.phase=this.pending?'UNCERTAIN':'CANCELLED';}
 // No automatic reset-to-IDLE or restart after uncertain/cancelled disposition.
 // Device-side reconciliation/lease release remains a separate required design.
}
export function capacity({sectors,largest,journal,healthy},bytes){
 if(!healthy||![sectors,largest,journal,bytes].every(Number.isInteger)||sectors<0||sectors>59||largest<0||largest>sectors||journal<0||journal>127||bytes<=0||bytes>81408)return {allowed:false};
 const needed=Math.ceil((512+bytes)/4096);
 return {allowed:largest>=needed&&journal>=2,needed,freePayloadSectors:sectors,largestExtent:largest,journalRecords:journal};
}
// Receiver-side specification: one last receipt, no packet queue or payload.
// This models idempotent application counts, NOT NOR mutations/durability.
export class Receiver {
 constructor(first){this.identity=Object.freeze({...first});this.offset=0;this.seq=0;this.last=null;this.applied=0;this.phase='ACTIVE';}
 accept(p){
  if(this.phase!=='ACTIVE'&&this.phase!=='COMMITTED')return null;
  const fields=['epoch','id','slot','digest','total'];
  if(fields.some(k=>p[k]!==this.identity[k]))return null;
  const same=(a,b)=>Object.keys(a).every(k=>a[k]===b[k])&&Object.keys(a).length===Object.keys(b).length;
  if(this.last&&same(this.last.packet,p))return this.last.ack;
  if(this.phase!=='ACTIVE'||p.seq!==this.seq+1||p.seq>0xffffffff||p.offset!==this.offset)return null;
  if(p.op==='WRITE'){
   if(!Number.isInteger(p.length)||p.length<=0||p.length>256||p.offset+p.length>p.total)return null;
   this.offset+=p.length;
  }else if(p.op==='COMMIT'){
   if(this.offset!==p.total||p.length!==0)return null;
   this.phase='COMMITTED';
  }else return null;
  ++this.applied;this.seq=p.seq;
  const ack=Object.freeze({...p,valid:true,result:'OK',durable:p.op==='COMMIT'});
  this.last={packet:Object.freeze({...p}),ack};return ack;
 }
 cancel(){if(this.phase==='ACTIVE')this.phase='CANCELLED';}
}
