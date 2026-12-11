/* SPDX-License-Identifier: GPL-3.0-only */
/* Test-only MIDI responder. Native descriptors, synthetic values; NEVER physical evidence. */
({proto, tables}) => {
 const E=new Function(proto+';return {frame,v14enc,strEnc};')();
 const info=()=>[...E.strEnc('FELUCCA U4.2 SIMULATED'),tables.ENG.length,118,tables.G_COUNT,16,110,...tables.ENG.flatMap(e=>E.strEnc(e.name)),4,16,0x58,2,82,1,119,0,23,0x58,1,82,1,118,0,7];
 let selected=0;
 const base=[...tables.physicalDescriptors[0][0].map(x=>x.def),42],g=tables.GP.map(x=>x.def);
 const tracks=Array.from({length:4},()=>[...base]);let p=tracks[0];
 window.__u42hardware=(id,v)=>{p[id]=v;};
 const desc=(scope,id)=>{const d=tables.physicalDescriptors[p[103]][scope][id];return [scope,id,d.fmt,...E.v14enc(d.min),...E.v14enc(d.max),...E.v14enc(d.def),...E.strEnc(d.label),...E.strEnc(d.unit),...(d.fmt===8?(d.names||[]).flatMap(E.strEnc):[])];};
 const input={id:'u41-input',name:'SIMULATED Felucca input',type:'input',state:'connected',onmidimessage:null,open:async()=>input,close:async()=>{}};
 const output={id:'u41-output',name:'SIMULATED Felucca output',type:'output',state:'connected',open:async()=>output,close:async()=>{},send(data){
  window.__u41sent.push(Array.from(data));const cmd=data[4],a=Array.from(data).slice(5,-1);let r;
  if(window.__u41scenario==='silent')return;
  if(cmd===1)r=window.__u41scenario==='short-info'?[1]:info();
  if(cmd===1&&window.__u41scenario==='unsupported')r=[...E.strEnc('OTHER DEVICE'),0];
  if(cmd===3){g[a[1]]=a[2]+128*a[3]-8192;r=[1,a[1],a[2],a[3]];}
  if(cmd===2)r=[a[0],a[1],...E.v14enc((a[0]?g:p)[a[1]])];
  if(cmd===5)r=window.__u41scenario==='bad-desc'?[]:desc(a[0],a[1]);
  if(cmd===10){const e=tables.ENG[a[0]],n=e.presets.map(x=>x.name);r=[a[0],n.length,...n.flatMap(E.strEnc),...e.titles.flatMap(E.strEnc)];}
  if(cmd===27){if(a.length){selected=a[0];p=tracks[selected];}r=[selected,4,...Array.from({length:4},()=>[8,0,...E.v14enc(104),0,0]).flat()];}
  if(cmd===9)r=[2,a[1],0];
  if(cmd===15)r=[8,80,...Array.from({length:8},()=>[0,0,0]).flat()];
  if(cmd===82&&(a[0]===1||a[0]===2)){
    const id=a[6]+128*a[7];if(a[0]===2){
      if(window.__u41scenario==='reject'){r=[2,4,1,1,a[3],a[4]];setTimeout(()=>input.onmidimessage?.({data:E.frame(cmd,r)}),0);return;}
      if(window.__u41scenario==='drop-before')return;
      tracks[a[5]][id]=a[8]+128*a[9]-8192;
      if(window.__u41scenario==='drop-after')return;
    }
    r=[a[0],0,1,1,a[3],a[4],a[5],a[6],a[7],...E.v14enc(tracks[a[5]][id])];
  }else if(cmd===82){const h=[a[0],0,1,1,a[3],a[4]];r=a[0]===0?[...h,119,0,23]:a[0]===3?[...h,a[5],8,0,119,0,...p.flatMap(E.v14enc)]:a[0]===5?[...h,tables.G_COUNT,0,...g.flatMap(E.v14enc)]:[];}
  if(r) setTimeout(()=>input.onmidimessage?.({data:E.frame(cmd,r)}),cmd===82&&window.__u41scenario==='slow-sync'?350:window.__u41scenario==='slow'?90:0);
 }};
 const access={sysexEnabled:true,inputs:new Map([[input.id,input]]),outputs:new Map([[output.id,output]]),onstatechange:null};
 window.__u41sent=[];window.__u41access=access;window.__u41input=input;
 Object.defineProperty(navigator,'requestMIDIAccess',{configurable:true,value:()=>{
  if(window.__u41scenario==='deny')return Promise.reject(new DOMException('Permission denied','NotAllowedError'));
  if(window.__u41scenario==='permission-wait')return new Promise(resolve=>{window.__u41permission=()=>resolve(access);});
  return Promise.resolve(access);
 }});
 addEventListener('DOMContentLoaded',()=>{
  const original=CGParameters;window.CGParameters=Object.freeze({...original,create(o){
    const api=original.create(o);window.__u42controller=api;window.__u42states=o.states;
    window.__u42confirmed=(scope,id)=>o.confirmed({scope,id});window.__u42context=o.context;return api;
  }});
 const n=document.createElement('p');n.textContent='SIMULATED TRANSPORT — NO PHYSICAL FM1';n.style='position:sticky;top:0;z-index:1000;padding:8px;background:#E5B75D;color:#211C18;font-weight:bold';document.body.prepend(n);});
}
