// SPDX-License-Identifier: GPL-3.0-only
import {execFileSync} from 'node:child_process';import fs from 'node:fs';import crypto from 'node:crypto';import assert from 'node:assert/strict';
const base='1f30fc1a8d21a9f0f253cf2f766a1a95a262838f',sha=x=>crypto.createHash('sha256').update(x).digest('hex');
const changed=execFileSync('git',['diff','--name-only',base,'--','firmware','assets','build.sh','build_coffee_grains.sh','tools/build.py','web/emu'],{encoding:'utf8'}).trim();assert.equal(changed,'');
const parent=execFileSync('git',['show',base+':web/editor.html'],{encoding:'utf8'}),current=fs.readFileSync('web/editor.html','utf8');const proto=s=>s.slice(s.indexOf('/*PROTO-BEGIN*/'),s.indexOf('/*PROTO-END*/'));assert.equal(proto(parent),proto(current));
const files=['web/emu/index.html','web/emu/worklet.js','web/emu/felucca_web.c','web/fm1backup.js','web/fm1ota.js','web/fm1pkg.js'];
const hashes=Object.fromEntries(files.map(f=>{const b=fs.readFileSync(f);assert.equal(sha(b),sha(execFileSync('git',['show',base+':'+f])));return[f,sha(b)];}));
const emu=fs.readFileSync('web/emu/index.html','utf8');assert.ok(emu.includes('document.getElementById("go").addEventListener("click", switchOn)'));assert.ok(!fs.existsSync('web/emu/prepare_worker.js'));assert.ok(!fs.existsSync('web/emu/startup.js'));
console.log(JSON.stringify({status:'PASS',base,firmware_changed:false,firmware_resource_delta:{application:0,static_ram:0,pool:0},protocol_body_sha256:sha(proto(current)),unchanged:hashes,worker_preparation:'absent in exact baseline; not restored',AudioContext:'unchanged deliberate go/switchOn boundary; WASM not executed'}));
