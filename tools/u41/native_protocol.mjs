// SPDX-License-Identifier: GPL-3.0-only
import fs from 'node:fs';import vm from 'node:vm';import assert from 'node:assert/strict';import {spawn} from 'node:child_process';import readline from 'node:readline';
const html=fs.readFileSync('web/editor.html','utf8'),ctx=vm.createContext({setTimeout,clearTimeout,setInterval,clearInterval,console});
vm.runInContext(fs.readFileSync('web/physical_connection.js','utf8'),ctx);
const E=vm.runInContext(html.slice(html.indexOf('/*PROTO-BEGIN*/'),html.indexOf('/*PROTO-END*/'))+';({Link,parse,req,CMD,stableDump})',ctx);
const child=spawn(process.argv[2],[],{stdio:['pipe','pipe','inherit']}),lines=readline.createInterface({input:child.stdout});let sends=0;
const L=ctx.CGPhysical.readOnlyLink(E.Link,b=>{sends++;child.stdin.write('F '+b.join(' ')+'\n');},()=>true);
lines.on('line',s=>{L.receive(s.split(' ').slice(1).map(Number));});
try{
 const info=ctx.CGPhysical.validateInfo(E.parse[E.CMD.INFO](await L.request(E.req.info())));
 const d=await E.stableDump(r=>L.request(r),info);assert.equal(d.p.length,118);assert.equal(d.personalityC,0);assert.equal(d.g.length,info.gcount);
 const samples=E.parse[E.CMD.SMP_INFO](await L.request(E.req.smpInfo()));assert.equal(samples.nslots,8);
 const before=sends;await assert.rejects(L.request([82,[2,1,1,1,0,0,118,0,100,64]]),/writes/);await assert.rejects(L.request([11,[0,0,1,0]]),/writes/);assert.equal(sends,before);
 console.log(JSON.stringify({status:'PASS',source:'actual native firmware editor.c/editor_stable.c via existing gateway; transport simulated',parameters:119,userSlots:8,wireRequests:sends,rejectedWrites:2}));
}finally{L.close();child.stdin.end();await new Promise(r=>child.once('exit',r));lines.close();}
