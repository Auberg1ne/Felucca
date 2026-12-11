/* SPDX-License-Identifier: GPL-3.0-only */
/* Test-only MIDI responder. Native descriptors, synthetic values; NEVER physical evidence. */
({proto, tables}) => {
 const E=new Function(proto+';return {frame,v14enc,strEnc};')();
 const info=()=>[...E.strEnc('FELUCCA U4.1 SIMULATED'),tables.ENG.length,118,tables.G_COUNT,16,110,...tables.ENG.flatMap(e=>E.strEnc(e.name)),4,16,0x58,2,82,1,119,0,23,0x58,1,82,1,118,0,7];
 const p=[...tables.TP.map(x=>x.def),...tables.ENG[8].edit.map(x=>x.def),42],g=tables.GP.map(x=>x.def);
 const desc=(scope,id)=>{const d=scope?tables.GP[id]:id<110?tables.TP[id]:tables.ENG[8].edit[id-110];return [scope,id,d.fmt,...E.v14enc(d.min),...E.v14enc(d.max),...E.v14enc(d.def),...E.strEnc(d.label),...E.strEnc(d.unit),...(d.fmt===8?(d.names||[]).flatMap(E.strEnc):[])];};
 const input={id:'u41-input',name:'SIMULATED Felucca input',type:'input',state:'connected',onmidimessage:null,open:async()=>input,close:async()=>{}};
 const output={id:'u41-output',name:'SIMULATED Felucca output',type:'output',state:'connected',open:async()=>output,close:async()=>{},send(data){
  window.__u41sent.push(Array.from(data));const cmd=data[4],a=Array.from(data).slice(5,-1);let r;
  if(window.__u41scenario==='silent')return;
  if(cmd===1)r=window.__u41scenario==='short-info'?[1]:info();
  if(cmd===1&&window.__u41scenario==='unsupported')r=[...E.strEnc('OTHER DEVICE'),0];
  if(cmd===2)r=[a[0],a[1],...E.v14enc((a[0]?g:p)[a[1]])];
  if(cmd===5)r=window.__u41scenario==='bad-desc'?[]:desc(a[0],a[1]);
  if(cmd===10){const e=tables.ENG[a[0]],n=e.presets.map(x=>x.name);r=[a[0],n.length,...n.flatMap(E.strEnc),...e.titles.flatMap(E.strEnc)];}
  if(cmd===27)r=[0,4,...Array.from({length:4},()=>[8,0,...E.v14enc(104),0,0]).flat()];
  if(cmd===9)r=[2,a[1],0];
  if(cmd===15)r=[8,80,...Array.from({length:8},()=>[0,0,0]).flat()];
  if(cmd===82){const h=[a[0],0,1,1,a[3],a[4]];r=a[0]===0?[...h,119,0,23]:a[0]===3?[...h,a[5],8,0,119,0,...p.flatMap(E.v14enc)]:a[0]===5?[...h,tables.G_COUNT,0,...g.flatMap(E.v14enc)]:[];}
  if(r) setTimeout(()=>input.onmidimessage?.({data:E.frame(cmd,r)}),cmd===82&&window.__u41scenario==='slow-sync'?350:window.__u41scenario==='slow'?90:0);
 }};
 const access={sysexEnabled:true,inputs:new Map([[input.id,input]]),outputs:new Map([[output.id,output]]),onstatechange:null};
 window.__u41sent=[];window.__u41access=access;window.__u41input=input;
 Object.defineProperty(navigator,'requestMIDIAccess',{configurable:true,value:()=>{
  if(window.__u41scenario==='deny')return Promise.reject(new DOMException('Permission denied','NotAllowedError'));
  if(window.__u41scenario==='permission-wait')return new Promise(resolve=>{window.__u41permission=()=>resolve(access);});
  return Promise.resolve(access);
 }});
 addEventListener('DOMContentLoaded',()=>{const n=document.createElement('p');n.textContent='SIMULATED TRANSPORT — NO PHYSICAL FM1';n.style='padding:8px;background:#E5B75D;color:#211C18;font-weight:bold';document.body.prepend(n);});
}
