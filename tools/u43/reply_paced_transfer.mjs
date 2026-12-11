// SPDX-License-Identifier: GPL-3.0-only
// Isolated qualification infrastructure ONLY. Not imported by the editor and no physical grant.
export async function transfer(E,validate,request,built,slot,{signal,onStage=()=>{}}={}){
 if(!Number.isInteger(slot)||slot<0||slot>=8)throw Error('Invalid user slot');validate(built.hdr,built.data);
 const hdr=built.hdr.slice(),data=built.data.slice();let touched=false,unresolved=false,committed=false,done=0;
 const cancel=()=>{if(signal?.aborted)throw Error('cancelled');};
 const check=(r,off)=>{if(!Array.isArray(r)||r.length!==(off==null?2:5)||!r.every(x=>Number.isInteger(x)&&x>=0&&x<128)||r[0]!==slot||(off!=null&&(r[1]+128*r[2]+16384*r[3])!==off))throw Error('Malformed/wrong sample acknowledgement');if(r.at(-1))throw Object.assign(Error('Native refusal rc '+r.at(-1)),{refused:true});};
 const ask=async(r,off)=>{cancel();touched=true;unresolved=true;const a=await request(r,{timeout:4000,retries:0});check(a,off);unresolved=false;};
 try{
  cancel();onStage({stage:'PREFLIGHT',done,total:data.length});
  const info=E.parse[E.CMD.SMP_INFO](await request(E.req.smpInfo()));if(info.nslots!==8||info.slotKiB*1024<512+data.length)throw Error('Unconfirmed eight-slot profile / upload ceiling');cancel();
  onStage({stage:'BEGIN',done,total:data.length});await ask(E.req.smpBegin(slot,data.length));
  for(let off=0;off<data.length;off+=256){onStage({stage:'WRITE',done,total:data.length});await ask(E.req.smpWrite(slot,512+off,data.subarray(off,off+256)),512+off);done+=Math.min(256,data.length-off);onStage({stage:'ACKNOWLEDGED',done,total:data.length});}
  onStage({stage:'END',done,total:data.length});await ask(E.req.smpEnd(slot,hdr));committed=true;cancel();
  onStage({stage:'VERIFY_RUNNING_METADATA',done,total:data.length});const metadata=E.parse[E.CMD.SMP_INFO](await request(E.req.smpInfo()));if(metadata.nslots!==8)throw Error('Metadata unavailable');
  return {stage:'COMMIT_ACKNOWLEDGED_REBOOT_REQUIRED',acknowledgedBytes:done,committed:true,runningMetadata:metadata,payloadReadback:false,hardwarePersistence:false};
 }catch(e){e.outcome=committed?'commit-acknowledged-verification-unavailable':unresolved&&!e.refused?'uncertain':touched?'interrupted':'cancelled-or-preflight-refused';e.acknowledgedBytes=done;throw e;}
}
