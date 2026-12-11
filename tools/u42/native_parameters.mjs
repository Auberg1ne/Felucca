// SPDX-License-Identifier: GPL-3.0-only
// Real firmware handlers through the existing C gateway. No physical FM1.
import fs from 'node:fs';import vm from 'node:vm';import assert from 'node:assert/strict';import {spawn} from 'node:child_process';import readline from 'node:readline';
const html=fs.readFileSync('web/editor.html','utf8'),ctx=vm.createContext({setTimeout,clearTimeout,setInterval,clearInterval,console,performance});
for(const f of ['physical_parameters','physical_connection'])vm.runInContext(fs.readFileSync('web/'+f+'.js','utf8'),ctx);
const E=vm.runInContext(html.slice(html.indexOf('/*PROTO-BEGIN*/'),html.indexOf('/*PROTO-END*/'))+';({Link,frame,parse,req,CMD,stableDump,stableTransaction,stableScalarRequest,stableScalarReply})',ctx);
const child=spawn(process.argv[2],[],{stdio:['pipe','pipe','inherit']}),lines=readline.createInterface({input:child.stdout});let reply,checks=0,sends=0,mode='',edits;
lines.on('line',s=>{const done=reply;reply=null;done?.(s.split(' ').slice(1).map(Number));});
const exchange=b=>new Promise(resolve=>{assert(!reply);reply=resolve;child.stdin.write('F '+b.join(' ')+'\n');});
const direct=async r=>(await exchange(E.frame(...r))).slice(5,-1); // Test setup only: never exposed by the UI.
let L=ctx.CGPhysical.readOnlyLink(E.Link,b=>{sends++;const mutation=b[4]===82&&b[5]===2;
 if(mutation&&mode==='drop-before'){mode='';return;}
 exchange(b).then(r=>{if(mutation&&mode==='bad-ack'){mode='';r[7]=3;}if(mutation&&mode==='drop-after'){mode='';return;}L.receive(r);});
},()=>true,r=>edits?.permit(r),r=>edits?.transmitted(r));
const req=r=>L.request(r),ok=v=>{assert(v);checks++;};let dump,info,desc,context,states;const browserTables=process.argv[3]?JSON.parse(fs.readFileSync(process.argv[3],'utf8')):null;if(browserTables)browserTables.physicalDescriptors=[];
async function snapshot(track){return E.stableTransaction(info,req,async s=>{
 const a=await req([82,[3,1,1,s.nonce%128,s.nonce>>7,track]]);return a.slice(11).reduce((out,v,i,a)=>{if(!(i%2))out.push(v+128*a[i+1]-8192);return out;},[]);
});}
async function install(){
 dump=await E.stableDump(req,info);const t=E.parse[E.CMD.TRACK](await req(E.req.track()));context={track:t.sel,engine:dump.engine,type:dump.p[103],insert:dump.p[96]};desc=[[],[]];
 for(const scope of [0,1])for(let i=0;i<(scope?info.gcount:info.pcount);i++)desc[scope][i]=E.parse[E.CMD.DESC](await req(E.req.desc(scope,i)));
 states=new Map();edits=ctx.CGParameters.create({states,alive:()=>true,valid:()=>true,descriptor:(s,i)=>desc[s][i],context:()=>context,confirmed:j=>(j.scope?dump.g:dump.p)[j.id],io:ctx.CGParameters.wireIO(E,info,req),commit(j,v){(j.scope?dump.g:dump.p)[j.id]=v;},notify(){},changed(){},select:r=>req(r)});
}
async function edit(s,id,v){edits.enqueue(s,id,v);await edits.idle();ok(states.get(s+':'+id).phase==='confirmed');return (s?dump.g:dump.p)[id];}
try{
 info=ctx.CGPhysical.validateInfo(E.parse[E.CMD.INFO](await req(E.req.info())));await install();
 const n=sends;await assert.rejects(req(E.req.set(1,0,100)),/writes/);checks++;ok(sends===n);edits.enable();ok(sends===n);
 // Four actual tracks, four actual personalities. Setup context only through test adapter.
 const trials=[];
 for(let t=0;t<4;t++)for(let type=0;type<4;type++){
  edits.close();await direct(E.req.track(t));await direct(E.req.set(0,103,type));await install();edits.enable();
  if(browserTables&&t===0)browserTables.physicalDescriptors[type]=desc;
  const before=await Promise.all([0,1,2,3].map(snapshot));const changed=new Set();
  const values=[[106,-50],[107,127],[106,0],[106,50],[106,0],[104,desc[0][104].min],[105,desc[0][105].max],[95,25],[108,80],[109,96],[110,1],[33,7],[34,8],[35,9],[36,10],[39,-20],[97,desc[0][97].min],[99,desc[0][99].min],[100,15]];
  for(const [id,v] of values){if(desc[0][id].max===desc[0][id].min)continue;await edit(0,id,v);changed.add(id);}
  ok(dump.p[110]===0); // Actual historical SRC alias normalization 1 -> 0.
  const after=await Promise.all([0,1,2,3].map(snapshot));
  for(let track=0;track<4;track++)for(let id=0;id<119;id++)if(track!==t||!changed.has(id))ok(before[track][id]===after[track][id]);
  ok(dump.personalityC===before[t][118]);trials.push({track:t,type,confirmed:changed.size});
 }
 // Distinct INSERT CRUSH descriptor: independent GRAIN cutoff/resonance remain unchanged.
 edits.close();await direct(E.req.set(0,96,5));await install();edits.enable();
 const filter=[dump.p[106],dump.p[107]];for(const id of [97,98,99,100])if(desc[0][id].min<desc[0][id].max)await edit(0,id,desc[0][id].max);
 ok(dump.p[106]===filter[0]&&dump.p[107]===filter[1]);
 for(const [id,v] of [[0,120],[1,40],[4,2],[5,80],[7,50],[8,60],[10,30],[11,40],[24,1]])ok(await edit(1,id,v)===v);
 // Supported edits cannot send unsupported globals, ID118, sample/storage/notes/updater/raw paths.
 for(const r of [[11,[0,0,1,0]],[12,[0,0,0,0]],[13,[]],[14,[0]],[9,[1,0]],[7,[8,0]],[24,[3]],[3,[1,20,8,64]],[82,[2,1,1,1,0,0,118,0,0,64]]]){const n=sends;await assert.rejects(req(r),/writes/);checks++;ok(sends===n);}
 for(const v of [-51,51]){assert.throws(()=>edits.enqueue(0,106,v),/Unsupported/);checks++;}
 // External scalar conflict / context change suspends before SET.
 await direct(E.req.set(0,106,-13));let count=sends;edits.enqueue(0,106,12);await edits.idle();ok(states.get('0:106').phase==='rejected'&&edits.suspended);ok((await snapshot(context.track))[106]===-13);
 await install();edits.enable();await direct(E.req.set(0,103,0));edits.enqueue(0,106,20);await edits.idle();ok(states.get('0:106').phase==='rejected');
 // Actual SET applied/lost ACK vs frame lost before application. Never blind retry.
 for(const drop of ['drop-after','drop-before']){await install();edits.enable();const old=dump.p[106];mode=drop;edits.enqueue(0,106,old===21?22:21);await edits.idle();ok(states.get('0:106').phase==='uncertain'&&!edits.authorized);const actual=(await snapshot(context.track))[106];ok(actual===(drop==='drop-after'?(old===21?22:21):old));}
 await install();edits.enable();mode='bad-ack';edits.enqueue(0,106,23);await edits.idle();ok(states.get('0:106').phase==='uncertain');
 await install();edits.enable();await edits.select(0);ok(!edits.authorized);await install();ok(context.track===0);
 if(browserTables)fs.writeFileSync(process.argv[4],JSON.stringify(browserTables));
 console.log(JSON.stringify({status:'PASS',checks,trials,wireRequests:sends,nativeHandlers:'unchanged firmware/editor.c and editor_stable.c',scope:'real native handlers, simulated wire; no physical FM1',uncertaintyCases:2}));
}finally{edits?.close();L.close();child.stdin.end();await new Promise(r=>child.once('exit',r));lines.close();}
