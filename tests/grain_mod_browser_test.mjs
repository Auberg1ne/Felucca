// SPDX-License-Identifier: GPL-3.0-only
import fs from 'node:fs';import vm from 'node:vm';import assert from 'node:assert/strict';
const html=fs.readFileSync('web/editor.html','utf8'),p=fs.readFileSync('firmware/src/params.c','utf8');
const firmware=JSON.parse('['+p.match(/N_MDST\[\] = \{([\s\S]*?)\};/)[1]+']');
const browser=JSON.parse('['+html.match(/const MDST = \[([^\]]+)\]/)[1]+']');assert.deepEqual(firmware,browser);assert.equal(browser.length,30);assert.deepEqual(browser.slice(20,23),['DEPTH','VEL','TIME']);
const context={dev:{info:{engines:['GRAIN']},dump:{engine:0,p:Array(119).fill(0)},pdesc:[]}};context.visible=(d)=>d&&d.max>d.min;vm.createContext(context);
vm.runInContext(html.slice(html.indexOf('function modDst('),html.indexOf('function buildGroups(')),context);
for(let t=0;t<4;t++){context.dev.dump.p[103]=t;for(const [name,labels]of Object.entries({'PERS B':['DRIFT','HOLD','RATE','INTERVAL'],'PERS C':['WIDTH','MOTION','GATE','HARMONICS'],'EFFECT':['SPREAD','DRIFT','CHAOS','SPARKLE']}))assert.equal(context.modDst({label:'DST1'},name),labels[t]);}
context.dev.info.pe0=110;context.dev.pdesc[115]={label:'SPRD',min:0,max:127};assert.equal(context.modDst({label:'DST1'},'E6'),'SPRD');assert.equal(context.modDst({label:'DST1'},'V-SPRD'),'V-SPRD');
assert.equal(context.modDst({label:'DST1'},'CUT'),'CUTOFF');assert.equal(context.modDst({label:'DST1'},'FLT'),'CUTOFF');assert.equal(context.modDst({label:'DST1'},'RESON'),'RESONANCE');
context.dev.info.engines=['ANALOG'];assert.equal(context.modDst({label:'DST1'},'CUT'),'CUT');assert.equal(context.modDst({label:'DST1'},'EFFECT'),'EFFECT');
// Descriptor names remain a bounded, variable-length tail. Old parsers ignore appended strings.
assert.match(html,/i <= o.max - o.min && i < 32/);assert.match(fs.readFileSync('firmware/src/editor.c','utf8'),/i < 32u/);
console.log('Browser matrix: exact 30-entry firmware/mock parity, stable old IDs, all personality labels and bounded enum transport passed');
