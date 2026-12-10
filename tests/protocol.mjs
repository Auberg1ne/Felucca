// SPDX-License-Identifier: GPL-3.0-only
import fs from 'node:fs';import vm from 'node:vm';import assert from 'node:assert/strict';import {execFileSync} from 'node:child_process';
const html=fs.readFileSync('site/editor.html','utf8'),base=execFileSync('git',['show','1f13685181957aa1cbda66aa0ee9fa9d05edd7b9:site/editor.html'],{encoding:'utf8'});let checks=0;
for(const [a,b] of [['/*PROTO-BEGIN*/','/*PROTO-END*/'],['/*STABLE-BEGIN*/','/*STABLE-END*/']]){assert.equal(html.slice(html.indexOf(a),html.indexOf(b)),base.slice(base.indexOf(a),base.indexOf(b)));checks++;}
for(const f of ['site/fm1backup.js','site/emu/editor_transport.js']){assert.equal(fs.readFileSync(f,'utf8'),execFileSync('git',['show',`1f13685181957aa1cbda66aa0ee9fa9d05edd7b9:${f}`],{encoding:'utf8'}));checks++;}
const proto=html.slice(html.indexOf('/*PROTO-BEGIN*/'),html.indexOf('/*PROTO-END*/'));
const E=vm.runInNewContext(proto+';({makeMockDevice,MOD119_PROFILE,Link,req,parse,CMD,negotiateStable,stableScalarRequest,stableDump})',{setTimeout,clearTimeout,setInterval,clearInterval,console});
assert.equal(E.MOD119_PROFILE.descriptors.length,119);checks++;
const m=E.makeMockDevice({profile:'mod119'}),input=[...m.access.inputs.values()][0],output=[...m.access.outputs.values()][0],link=new E.Link(x=>output.send(x),{timeout:100});input.onmidimessage=e=>link.receive(e.data);const rq=r=>link.request(r,{retries:0});
const info=E.parse[E.CMD.INFO](await rq(E.req.info()));assert.equal(info.pcount,118);assert.equal(info.stable.count,119);checks+=2;
for(let type=0;type<4;type++){
 await rq(E.req.set(0,103,type));
 for(let id=0;id<118;id++){
  const expected=id===104||id===105?E.MOD119_PROFILE.personalities[type].controls[id-104]:E.MOD119_PROFILE.descriptors[id];const d=E.parse[E.CMD.DESC](await rq(E.req.desc(0,id)));delete d.scope;delete d.id;assert.deepEqual(JSON.parse(JSON.stringify(d)),JSON.parse(JSON.stringify({...expected,names:expected.names??[]})));checks++;
 }
 for(const c of [0,1,55,100]){const session=await E.negotiateStable(info,rq,50+type+c);await rq(E.stableScalarRequest(session,0,118,c));const d=await E.stableDump(rq,info);assert.equal(d.personalityC,c);checks++;}
}
const names=E.parse[E.CMD.NAMES](await rq(E.req.names(8)));assert.equal(names.names.length,20);checks++;
for(let pi=0;pi<20;pi++){
 const s=await E.negotiateStable(info,rq,100+pi);await rq(E.stableScalarRequest(s,0,118,0));await rq(E.stableScalarRequest(s,0,109,64));await rq(E.req.preset(8,pi));const d=await E.stableDump(rq,info);assert.deepEqual([...d.p,d.personalityC],JSON.parse(JSON.stringify(E.MOD119_PROFILE.presets[pi].p)));checks++;
 if(pi>=4){await assert.rejects(rq(E.req.preset(8,0)));assert.equal(m.state.preset,pi);checks+=2;}
}
// Ambiguous raw119 input remains rejected atomically by the existing gateway.
const before=JSON.stringify(m.state.tracks);await assert.rejects(rq([E.CMD.SET,[2,...Array(119).fill(0)]]));assert.equal(JSON.stringify(m.state.tracks),before);checks+=2;
// Old negotiated sessions and unsupported protocol versions cannot write.
const stale=await E.negotiateStable(info,rq,700);await E.negotiateStable(info,rq,701);
const snap=JSON.stringify(m.state.tracks);const bad=await rq(E.stableScalarRequest(stale,0,118,55));assert.notEqual(bad[1],0);assert.equal(JSON.stringify(m.state.tracks),snap);checks+=2;
const current=await E.negotiateStable(info,rq,702),unsupported=E.stableScalarRequest(current,0,118,55);unsupported[1][1]=99;const rejected=await rq(unsupported);assert.notEqual(rejected[1],0);assert.equal(JSON.stringify(m.state.tracks),snap);checks+=2;
link.close();m.stop();console.log(JSON.stringify({result:'PASS',checks,all119_descriptors:'preserved',four_personalities:4,presets:20,protocol_and_stable_blocks:'byte-identical',backup_and_readonly_modules:'byte-identical',unsafe_nonzero_D_replacement:'refused',ambiguous_bulk:'atomically refused'}));
