// SPDX-License-Identifier: GPL-3.0-only
// Preparation tests only: existing isolated transfer fixture, never a device grant.
import fs from 'node:fs';
import vm from 'node:vm';
import assert from 'node:assert/strict';
import {transfer} from '../u43/reply_paced_transfer.mjs';
const html=fs.readFileSync('web/editor.html','utf8');
const context=vm.createContext({ArrayBuffer,Uint8Array,Int16Array,Float64Array,DataView,setTimeout,clearTimeout,setInterval,clearInterval});
vm.runInContext(fs.readFileSync('web/sample_laboratory.js','utf8'),context);
vm.runInContext(fs.readFileSync('web/physical_connection.js','utf8'),context);
const E=vm.runInContext(html.slice(html.indexOf('/*PROTO-BEGIN*/'),html.indexOf('/*PROTO-END*/'))+';({req,parse,CMD,parseWav,resample,buildSlot,crc32,IMA_STEP,IMA_IDX,unpack7})',context);
const L=context.CGSampleLab.make(E),P=context.CGPhysical;
const sample=L.prepare(new Float64Array(16),0,16,'CONTRACT');
const info=[8,80,...Array.from({length:8},()=>[0,0,0]).flat()];
let checks=0;
const ok=v=>{assert(v);++checks;};
ok(!context.CGSampleLab.physicalUploadAvailable);
for(const cmd of [11,12,13,14])ok(!P.allowed([cmd,[0,0,0,0]]));
const meta=E.parse[E.CMD.SMP_INFO](info);
ok(meta.nslots===8 && meta.slotKiB===80);
for(const field of ['freeSectors','largestExtent','journalEntries','lease','sessionGeneration'])ok(!(field in meta));

// Abandon while WRITE is unresolved: no further packet/retry/erase; a late ACK
// cannot make this cancelled transfer continue to END. No timeout/retry loop.
const cancel=new AbortController();let resolveWrite,calls=[];
const operation=transfer(E,L.validate,async([cmd,a])=>{
 calls.push(cmd);
 if(cmd===15)return info;
 if(cmd===12)return new Promise(resolve=>{resolveWrite=()=>resolve([0,a[1],a[2],a[3],0]);});
 return [0,0];
},sample,0,{signal:cancel.signal});
for(let i=0;i<8 && !resolveWrite;++i)await Promise.resolve();
ok(typeof resolveWrite==='function');cancel.abort();
const stopped=calls.length;await Promise.resolve();ok(calls.length===stopped);
resolveWrite();
await assert.rejects(operation,e=>{ok(e.outcome==='interrupted');return true;});
ok(!calls.includes(13)&&!calls.includes(14)&&calls.filter(c=>c===12).length===1);

// Lost completion has uncertain disposition; do not retry, erase or claim
// that the device rejected an operation which might have been applied.
calls=[];
await assert.rejects(transfer(E,L.validate,async([cmd])=>{
 calls.push(cmd);if(cmd===15)return info;if(cmd===12)throw Error('disconnected after unknown application');return [0,0];
},sample,0),e=>{ok(e.outcome==='uncertain');return true;});
ok(calls.filter(c=>c===12).length===1&&!calls.includes(13)&&!calls.includes(14));

// Explicit counterexample, NOT a new safe protocol: old slot-only ACKs contain
// no session identity. A same-shaped stale ACK is indistinguishable here. The
// real editor must therefore remain closed; this fixture is not authorization.
const accepted=await transfer(E,L.validate,async([cmd,a])=>cmd===15?info:
 cmd===12?[0,a[1],a[2],a[3],0]:[0,0],sample,0);
ok(accepted.committed && !accepted.hardwarePersistence && !accepted.payloadReadback);
ok(accepted.stage==='COMMIT_ACKNOWLEDGED_REBOOT_REQUIRED');
ok(!context.CGSampleLab.physicalUploadAvailable);
console.log(JSON.stringify({status:'PASS_PREPARATION_ONLY',checks,
 sessionBoundProtocol:'MISSING; stale matching ACK counterexample retained',
 capacityAuthority:'MISSING in SMP_INFO; eight logical slots is not free space',
 retries:0,physicalMutations:'DISABLED'}));
